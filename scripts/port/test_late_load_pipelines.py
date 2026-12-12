"""Check the macOS audit's own pipeline cache (late_load_pipelines.py), the audit's use of it, and
the report's long frames and pipeline events. No game, no ROM, and no cache outside a temporary folder."""
import os
import plistlib
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parent/'bench'))

import bench_metrics as metrics  # noqa: E402
import late_load_audit as audit  # noqa: E402
import late_load_pipelines as pipelines  # noqa: E402
import late_load_report as report  # noqa: E402

HEADER = '# ge-bench 1 tickhz=0 render_thread=1 fixedtick=1 nosleep=1 reason=end\n'+','.join(metrics.COLUMNS)+'\n'
AUDIT_ID = 'example.cold-1.iron-sights'


def frames(rows, stage=33):
    """Frame log rows of (the renderer's microseconds, tick)."""
    return metrics.parse_log(HEADER+''.join(f'{run+500},{run},0,0,100,0,0,100,{stage},{tick},0,0,0,0,0\n'
                                            for run, tick in rows))[1]


class TemporaryFolder(unittest.TestCase):
    def setUp(self):
        self.folder = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.folder, ignore_errors=True)


class IdentifierTests(unittest.TestCase):
    def test_an_example_identifier_is_taken(self):
        self.assertEqual(pipelines.check_id(AUDIT_ID), AUDIT_ID)

    def test_the_shipped_game_and_paths_are_refused(self):
        for bundle_id in ('io.github.prizz.iron-sights', 'example.', 'example.a/../b', 'example.a b', '', 'com.apple.metal'):
            with self.subTest(bundle_id=bundle_id), self.assertRaises(ValueError):
                pipelines.check_id(bundle_id)


class BundleTests(TemporaryFolder):
    def test_the_stand_in_names_the_identifier_and_stays_out_of_the_dock(self):
        # Arrange
        executable = self.folder/'IronSights'
        executable.write_bytes(b'game')

        # Act
        copy = pipelines.make_bundle(executable, self.folder/'dam', AUDIT_ID)

        # Assert
        contents = self.folder/'dam'/pipelines.BUNDLE_NAME/'Contents'
        info = plistlib.loads((contents/'Info.plist').read_bytes())
        self.assertEqual(copy, contents/'MacOS'/'IronSights')
        self.assertEqual(copy.read_bytes(), b'game')
        self.assertEqual((info['CFBundleIdentifier'], info['CFBundleExecutable'], info['LSUIElement']),
                         (AUDIT_ID, 'IronSights', True))
        self.assertTrue((contents/'Resources'/'Data'/'shaders_base.txt').is_file())

    def test_the_default_files_are_the_platform_check_s(self):
        # Arrange
        import macos_platform_cases

        # Assert: one list of what a bundle carries for a first run
        self.assertEqual(pipelines.DEFAULT_FILES, macos_platform_cases.DEFAULT_FILES)


class CacheTests(TemporaryFolder):
    def test_a_cache_is_measured_and_forgotten(self):
        # Arrange
        cache = pipelines.cache_folder(AUDIT_ID, self.folder)
        (cache/'com.apple.metal'/'1').mkdir(parents=True)
        (cache/'com.apple.metal'/'1'/'functions.data').write_bytes(b'x'*700)
        other = self.folder/'com.apple.metal'
        other.mkdir()

        # Act
        size = pipelines.cache_bytes(cache)
        forgotten = pipelines.forget(AUDIT_ID, self.folder)

        # Assert: only the identifier's own folder goes
        self.assertEqual(size, 700)
        self.assertTrue(forgotten)
        self.assertFalse(cache.exists())
        self.assertTrue(other.is_dir())

    def test_an_identifier_never_used_has_no_cache(self):
        self.assertEqual(pipelines.cache_bytes(pipelines.cache_folder(AUDIT_ID, self.folder)), 0)
        self.assertFalse(pipelines.forget(AUDIT_ID, self.folder))


class AuditOptionTests(TemporaryFolder):
    def options(self, *extra):
        exe = self.folder/'IronSights'
        exe.write_bytes(b'')
        return audit.parse_options(['--exe', str(exe), '--no-pack', '--out', str(self.folder/'out'), *extra])

    @unittest.skipUnless(sys.platform == 'darwin', 'a bundle identifier is for a macOS audit')
    def test_a_bundled_run_keeps_its_root_in_its_own_folder(self):
        # Arrange
        options = self.options('--bundle-id', AUDIT_ID)

        # Act
        env = audit.run_env('dam', self.folder/'rom', self.folder/'dam', options, platform='darwin')

        # Assert: a bundled game's root would else be the player's folder under HOME
        self.assertEqual(env['GE_DATA_ROOT'], str(self.folder/'dam'))
        self.assertEqual(env['HOME'], str(self.folder/'dam'/'home'))

    def test_a_bare_run_has_no_data_root(self):
        # Act
        env = audit.run_env('dam', self.folder/'rom', self.folder/'dam', self.options(), platform='darwin')

        # Assert
        self.assertEqual(env.get('GE_DATA_ROOT'), os.environ.get('GE_DATA_ROOT'))

    def test_the_shipped_identifier_is_refused(self):
        for option in ('--bundle-id', '--forget-bundle-id'):
            with self.subTest(option=option), self.assertRaises(SystemExit):
                self.options(option, 'io.github.prizz.iron-sights')


class LongFrameTests(unittest.TestCase):
    def test_long_frames_are_frames_of_play_the_renderer_took_long_over(self):
        # Arrange: a 400 ms load frame, then play with two frames of 12 ms or more
        rows = [(400000, 2), (3000, 5), (14400, 62), (11999, 63), (47500, 544)]

        # Act
        summary = report.summarize_run('dam', 33, frames(rows), [], 4000, 5)

        # Assert
        self.assertEqual(summary['long_frames'], 2)
        self.assertEqual(summary['long_ticks'], [62, 544])
        self.assertAlmostEqual(summary['long_ms'], 61.9)

    def test_the_report_counts_long_frames_and_pipeline_events(self):
        # Arrange
        _, events = report.parse_latelog('# ge-latelog 1\nS 33 5\n'
                                         'L 33 62 pipelines 14400 0000000001081000 10000001 into the scene, blending\n')
        summary = report.summarize_run('dam', 33, frames([(400000, 2), (14400, 62)]), events, 4000, 5)
        summary['events'] = events

        # Act
        text = report.markdown([summary], [], {'settings': 'original textures', 'dwell': 24, 'budget_ms': 4.0,
                                               'long_ms': 12.0})

        # Assert
        row = next(line for line in text.splitlines() if line.startswith('| dam |'))
        self.assertIn('| 1 / 14.4 |', row)
        self.assertTrue(row.endswith('| 1 / 14.4 (tick 62) |'))
        self.assertIn('Long frames in all: 1, 14 ms of drawing.', text)
        self.assertIn('| Pipelines |', text)


if __name__ == '__main__':
    unittest.main()
