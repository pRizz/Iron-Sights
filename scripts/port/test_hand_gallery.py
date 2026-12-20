"""ROM-free tests for gallery pixels, completeness and the before-and-after comparison."""
import contextlib
import importlib.util
import io
import os
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location('gallery', Path(__file__).with_name('hand_gallery.py'))
gallery = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gallery)

PLAIN = b'\x30\x34\x3c'
OTHER = b'\x40\x44\x4c'


def command(root, *args):
    return subprocess.check_output(['git', '-C', str(root), *args], stderr=subprocess.PIPE)


def repository(root):
    command(root, 'init', '--initial-branch=main')


def references(directory, changed=(), renderer='Synthetic test'):
    """A whole synthetic gallery in DIRECTORY; the cells named in CHANGED get another colour."""
    rows = []
    for case in gallery.cases():
        colour = OTHER if case['file'] in changed else PLAIN
        rows.append(dict(case, **gallery.asset(case['file'], 960, 540, 3, colour*(960*540), directory)))
    icons = []
    for slot, name in enumerate(gallery.ICON_NAMES):
        if slot and name:
            icons.append(dict(id=slot, name=name, **gallery.asset(
                f'images/icons/{slot:02d}-{name}.png', 512, 160, 4, b'\x11\x22\x33\xff'*(512*160), directory)))
    manifest = dict(schema=3, recipe=gallery.RECIPE, rom_sha256='fixture', renderer={'renderer': renderer},
                    repeat_verified=True, independent_pass_verified=True, cases=rows, icons=icons)
    (directory/'manifest.json').write_text(json.dumps(manifest, indent=2, sort_keys=True)+'\n')
    (directory/'index.html').write_text(gallery.page(manifest), encoding='utf-8', newline='\n')
    return manifest


def run_main(root, *args):
    """Run the CLI against a temporary folder; returns (exit code, stdout)."""
    output = io.StringIO()
    with contextlib.redirect_stdout(output), contextlib.redirect_stderr(io.StringIO()):
        code = gallery.main([str(arg) for arg in args], root)
    return code, output.getvalue()


@contextlib.contextmanager
def no_global_git_config(folder):
    """Hide the machine's own Git configuration from the code under test."""
    empty = Path(folder)/'empty.gitconfig'
    empty.write_text('')
    with mock.patch.dict(os.environ, GIT_CONFIG_GLOBAL=str(empty), GIT_CONFIG_NOSYSTEM='1'):
        yield


class Gallery(unittest.TestCase):
    def test_default_windows_build_refuses_a_running_player(self):
        # Arrange: the process check reports an active player. No builder may run.
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            with mock.patch.object(gallery.os, 'name', 'nt'), mock.patch.object(gallery.subprocess, 'run',
                    return_value=mock.Mock(returncode=1)) as process_check:
                # Act / Assert
                with self.assertRaisesRegex(ValueError, 'Player executable is running'):
                    gallery.build(root, root)
                self.assertEqual(process_check.call_count, 1)

    def test_matrix_coordinates(self):
        rows = gallery.cases()
        self.assertEqual(len(rows), 108)
        self.assertEqual(len({row['file'] for row in rows}), 108)
        for i, row in enumerate(rows):
            self.assertEqual(row['id'], i)
            # The game's joyPortHandGallery uses the same case arithmetic.
            hip = i >= 72
            self.assertEqual(row['wardrobe'], gallery.WARDROBES[(i-72)//6 if hip else i//12])
            self.assertEqual(row['weapon_id'], (4, 8, 7)[(i-72)//2 % 3 if hip else i//4 % 3])
            self.assertEqual(row['mode'], 'hip_arms' if hip else ('regular', 'ads')[i//2 % 2])
            self.assertEqual(row['variant'], ('stock', 'fork')[i % 2])
        self.assertEqual(sum(name is not None for name in gallery.ICON_NAMES[1:]), 38)

    def test_canonical_png(self):
        for channels in (3, 4):
            raw = bytes(i % 256 for i in range(15*11*channels))
            encoded = gallery.png_encode(15, 11, raw, channels)
            self.assertEqual(encoded, gallery.png_encode(15, 11, raw, channels))
            self.assertEqual(gallery.png_decode(encoded), (15, 11, channels, raw))
            for bad in (encoded[:-1], encoded[:45]+b'x'+encoded[46:]):
                with self.assertRaises(ValueError):
                    gallery.png_decode(bad)
        with self.assertRaises(ValueError):
            gallery.png_encode(1, 1, b'abc', 4)

    def test_bmp_color_stride_and_orientation(self):
        width, height = 960, 540
        top, bottom = b'\x12\x34\x56'*width, b'\xab\xcd\xef'*width
        bgr = bytearray(top*(height-1)+bottom)
        bgr[0::3], bgr[2::3] = bgr[2::3], bgr[0::3]
        rows = [bytes(bgr[y*width*3:(y+1)*width*3]) for y in range(height)]
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'capture.bmp'
            for signed_height in (height, -height):
                pixels = b''.join(reversed(rows) if signed_height > 0 else rows)
                header = b'BM'+struct.pack('<IHHI', 54+len(pixels), 0, 0, 54)
                header += struct.pack('<IiiHHIIiiII', 40, width, signed_height, 1, 24, 0, len(pixels), 0, 0, 0, 0)
                path.write_bytes(header+pixels)
                self.assertEqual(gallery.bmp_pixels(path), top*(height-1)+bottom)

    def test_repeat_capture_rejects_missing_and_changing_pixels(self):
        with mock.patch.object(gallery, 'bmp_pixels', return_value=b'fixed'):
            log = ''
            for row in gallery.cases():
                for sample in (1, 2):
                    log += (f"ge: hand-gallery capture case={row['id']} sample={sample} item={row['weapon_id']} "
                            f"wardrobe={gallery.WARDROBES.index(row['wardrobe'])} ads={int(row['mode']=='ads')} stock={int(row['variant']=='stock')} "
                            f"hip={int(row['mode']=='hip_arms')}\n"
                            f"gfx: wrote shot_{row['id']*2+sample:05}.bmp\n")
            log += 'ge: hand-gallery complete cases=108 samples=216\n'
            self.assertEqual(len(gallery.capture_pass(log, Path('.'))), 108)
            with self.assertRaises(ValueError):
                gallery.capture_pass(log.replace('sample=1 item=4', 'sample=2 item=4', 1), Path('.'))
            with mock.patch.object(gallery, 'bmp_pixels', side_effect=[b'a', b'b']+[b'a']*214):
                with self.assertRaisesRegex(ValueError, 'Non-deterministic'):
                    gallery.capture_pass(log, Path('.'))

    def test_a_whole_gallery_passes_its_check(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            directory = Path(folder)
            manifest = references(directory)
            # Act
            checked = gallery.check_gallery(directory)
            # Assert
            self.assertEqual(checked, manifest)

    def test_check_rejects_a_damaged_image(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            directory = Path(folder)
            references(directory)
            path = directory/gallery.cases()[0]['file']
            path.write_bytes(path.read_bytes()[:-1])
            # Act / Assert
            with self.assertRaisesRegex(ValueError, 'Truncated PNG'):
                gallery.check_gallery(directory)

    def test_check_rejects_a_gallery_of_the_retired_gate(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: schema 2 carried the source fingerprints the gate compared.
            directory = Path(folder)
            manifest = references(directory)
            manifest.update(schema=2, inputs_sha256='old', strict_inputs_sha256='old')
            (directory/'manifest.json').write_text(json.dumps(manifest))
            # Act / Assert
            with self.assertRaisesRegex(ValueError, 'generate it again'):
                gallery.check_gallery(directory)

    def test_compare_of_equal_galleries_finds_no_change(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before)
            references(after)
            # Act
            changed = gallery.compare(before, after)
            # Assert
            self.assertEqual(changed, [])
            self.assertIn('No cell changed', (after/'changes.html').read_text(encoding='utf-8'))

    def test_compare_names_the_changed_cells_and_shows_both_pictures(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            cell = gallery.cases()[5]['file']
            references(before)
            references(after, changed=(cell,))
            # Act
            changed = gallery.compare(before, after)
            # Assert
            self.assertEqual(changed, [cell])
            page = (after/'changes.html').read_text(encoding='utf-8')
            self.assertIn(f'src="../before/{cell}"', page)
            self.assertIn(f'src="{cell}"', page)

    def test_compare_leaves_the_after_gallery_whole(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: the changes page is written into the after gallery.
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before)
            references(after)
            gallery.compare(before, after)
            # Act / Assert: a second comparison still accepts it
            self.assertEqual(gallery.compare(before, after), [])

    def test_compare_refuses_a_gallery_with_a_missing_cell(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before)
            references(after)
            (after/gallery.cases()[0]['file']).unlink()
            # Act / Assert
            with self.assertRaises((ValueError, OSError)):
                gallery.compare(before, after)

    def test_compare_refuses_galleries_from_two_renderers(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: two machines' pictures differ in every cell, so the count would mean nothing.
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before, renderer='NVIDIA')
            references(after, renderer='Apple')
            # Act / Assert
            with self.assertRaisesRegex(ValueError, 'different renderers'):
                gallery.compare(before, after)

    def test_cli_compare_reports_a_change_and_exits_0(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            cell = gallery.cases()[0]['file']
            references(before)
            references(after, changed=(cell,))
            # Act
            code, output = run_main(Path(folder), 'compare', before, after)
            # Assert
            self.assertEqual(code, 0)
            self.assertIn('Changed cells: 1 of 146', output)
            self.assertIn(cell, output)

    def test_cli_compare_expect_none_exits_1_on_a_change(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before)
            references(after, changed=(gallery.cases()[0]['file'],))
            # Act
            code, _ = run_main(Path(folder), 'compare', before, after, '--expect-none')
            # Assert
            self.assertEqual(code, 1)

    def test_cli_compare_expect_none_exits_0_without_a_change(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            before, after = Path(folder)/'before', Path(folder)/'after'
            references(before)
            references(after)
            # Act
            code, output = run_main(Path(folder), 'compare', before, after, '--expect-none')
            # Assert
            self.assertEqual(code, 0)
            self.assertIn('Changed cells: 0 of 146', output)

    def test_generate_writes_to_the_ignored_folder_unless_told_where(self):
        # Arrange
        root = Path('/repo')
        # Act / Assert
        self.assertEqual(gallery.destination_for(root, None), root/'build/hand-gallery/current')
        self.assertEqual(gallery.destination_for(root, Path('/elsewhere/mine')), Path('/elsewhere/mine'))

    def test_generate_replaces_only_a_gallery_or_an_empty_folder(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            earlier, empty, other = Path(folder)/'earlier', Path(folder)/'empty', Path(folder)/'other'
            for directory in (earlier, empty, other):
                directory.mkdir()
            (earlier/'manifest.json').write_text('{}')
            (other/'notes.txt').write_text('mine')
            # Act / Assert
            gallery.replaceable(earlier)
            gallery.replaceable(empty)
            gallery.replaceable(Path(folder)/'absent')
            with self.assertRaisesRegex(ValueError, 'not a gallery'):
                gallery.replaceable(other)

    def test_rom_comes_from_ge_rom_before_the_repository_root(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root = Path(folder)
            named, inside = root/'mine.z64', root/'baserom.u.z64'
            named.write_bytes(b'a')
            inside.write_bytes(b'b')
            # Act / Assert
            with mock.patch.dict(os.environ, GE_ROM=str(named)):
                self.assertEqual(gallery.rom_path(root), named)
            with mock.patch.dict(os.environ):
                os.environ.pop('GE_ROM', None)
                self.assertEqual(gallery.rom_path(root), inside)
                inside.unlink()
                with self.assertRaisesRegex(ValueError, 'GE_ROM'):
                    gallery.rom_path(root)

    def test_capture_window_is_hidden_on_a_mac_only(self):
        # Arrange / Act / Assert: Windows hides it through the process's start-up flags.
        self.assertEqual(gallery.hidden_window_variables('darwin'),
                         {'GE_WINDOW_HIDDEN': '1', 'SDL_MAC_BACKGROUND_APP': '1'})
        self.assertEqual(gallery.hidden_window_variables('win32'), {})
        self.assertEqual(gallery.hidden_window_variables('linux'), {})

    def test_before_build_takes_the_after_trees_generator_and_options(self):
        # Arrange
        cache = ('# comment\nCMAKE_BUILD_TYPE:STRING=Debug\nGE_VIDEO:BOOL=ON\nGE_POINTER_BITS:STRING=64\n'
                 'GE_MACOS_TARGET_APPLIED:INTERNAL=11.0\nCMAKE_GENERATOR:INTERNAL=Ninja\n'
                 'CMAKE_C_COMPILER:FILEPATH=/usr/bin/cc\nSDL2_DIR:PATH=/opt/sdl\n')
        # Act
        options = gallery.tree_options(cache)
        # Assert: internal entries and the machine's own paths are left for CMake to find again
        self.assertEqual(options, ['-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Debug', '-DGE_VIDEO=ON', '-DGE_POINTER_BITS=64'])

    def test_an_older_hooks_pre_commit_call_passes_and_checks_nothing(self):
        # Arrange: worktrees share one checkout's hook file, which may still be the gate's
        # Act
        code = gallery.main(['pre-commit'], root=Path('missing-so-nothing-is-read'))
        # Assert
        self.assertEqual(code, 0)

    def test_install_hook_points_the_clone_at_the_repositorys_hooks(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root = Path(folder)/'repo'
            root.mkdir()
            repository(root)
            with no_global_git_config(folder):
                # Act
                gallery.install_hook(root)
                # Assert
                self.assertEqual(command(root, 'config', '--local', 'core.hooksPath').strip(), b'.githooks')

    def test_installer_keeps_existing_hooks(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            repository(root)
            hook = root/'.git/hooks/pre-commit'
            hook.write_text('#!/bin/sh\nexit 0\n')
            with self.assertRaisesRegex(ValueError, 'existing pre-commit'):
                gallery.install_hook(root)
            self.assertEqual(hook.read_text(), '#!/bin/sh\nexit 0\n')


if __name__ == '__main__':
    unittest.main()
