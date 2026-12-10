"""Check inventory classification and isolated mission audit verdicts."""
import json
from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import audit_buffers as audit
import lp64_play_run
from tvos_sim_testkit import UDID, FakeSimulator


class AuditTests(unittest.TestCase):
    def test_inventory_keeps_candidates_distinct(self):
        record = audit.source_record('port/src/example.c', b'// strcpy(candidate)\nmemcpy(a,b,4);\n')
        self.assertEqual(record['domain'], 'platform-fork')
        self.assertEqual(record['lines'], 2)
        self.assertEqual(record['sites'], [{'line': 1, 'kind': 'unbounded_text'},
                                           {'line': 2, 'kind': 'memory_copy'}])
        self.assertEqual(audit.domain('assets/model.c'), 'generated-assets')
        self.assertEqual(audit.domain('src/libultra/audio/load.c'), 'inherited-audio-library')
        self.assertEqual(audit.domain('port/web/input.c'), 'web-native-bridge')

    def test_mission_requires_launch_completion_and_clean_sanitizers(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom = folder/'headless', folder/'rom'
            executable.write_bytes(b'test')
            rom.write_bytes(b'test')
            child_paths = []

            def run(args, cwd, env, stdout, **kwargs):
                child_paths.append(Path(args[0]))
                self.assertEqual(Path(cwd), Path(args[0]).parent)
                self.assertNotEqual(Path(cwd), folder)
                self.assertEqual(env['GE_STAGE'], 'dam')
                self.assertNotIn('GE_INPUTPLAY', env)
                stdout.write(sample)
                return type('Result', (), {'returncode': 0})()

            for sample, expected in [
                ('GE_STAGE direct launch: dam\nframe limit reached: frames=900', True),
                ('frame limit reached: frames=900', False),
                ('GE_STAGE direct launch: dam\nruntime error: bad', False),
                ('GE_STAGE direct launch: dam\nframe limit reached: frames=899', False),
            ]:
                with patch.object(audit, 'MISSIONS', ('dam',)), \
                        patch.object(audit.subprocess, 'run', side_effect=run), \
                        patch.dict(os.environ, {'GE_INPUTPLAY': 'user-input'}), redirect_stdout(StringIO()):
                    status = audit.mission_smoke(executable, rom, folder/'results.json', 900, 1)
                self.assertEqual(status, 0 if expected else 1)
                self.assertEqual(json.loads((folder/'results.json').read_text())[0]['passed'], expected)
            self.assertTrue(all(not path.exists() for path in child_paths))
            self.assertEqual(executable.read_bytes(), b'test')

    def smoke_env(self, **options):
        """The environment the one-mission smoke gives its child, with OPTIONS for mission_smoke."""
        seen = {}

        def run(args, cwd, env, stdout, **kwargs):
            seen.update(env)
            stdout.write('GE_STAGE direct launch: dam\nframe limit reached: frames=600')
            return type('Result', (), {'returncode': 0})()

        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            (folder/'headless').write_bytes(b'test')
            (folder/'rom').write_bytes(b'test')
            with patch.object(audit, 'MISSIONS', ('dam',)), patch.object(audit.subprocess, 'run', side_effect=run), \
                    redirect_stdout(StringIO()):
                audit.mission_smoke(folder/'headless', folder/'rom', folder/'results.json', 600, 1, **options)
        return seen

    def test_fixed_tick_runs_one_field_a_frame_with_the_census_lines(self):
        # Arrange: lp64_census.py compares two smokes, which load the same only on the same game time

        # Act
        seen = self.smoke_env(fixed_tick=True)

        # Assert
        self.assertEqual((seen['GE_FIXEDTICK'], seen['GE_LP64_CENSUS']), ('1', '1'))

    def test_default_smoke_keeps_the_game_clock(self):
        # Act
        seen = self.smoke_env()

        # Assert
        self.assertEqual(('GE_FIXEDTICK' in seen, 'GE_LP64_CENSUS' in seen), (False, False))

    def test_leak_mode_enables_lsan_and_rejects_leaks(self):
        self.assertEqual(audit.sanitizer_env(False), {'ASAN_OPTIONS': 'detect_leaks=0'})
        leaks = audit.sanitizer_env(True)
        self.assertEqual(leaks['ASAN_OPTIONS'], 'detect_leaks=1')
        self.assertIn('suppressions=' + str(audit.LSAN_SUPPRESSIONS), leaks['LSAN_OPTIONS'])
        self.assertTrue(audit.LSAN_SUPPRESSIONS.is_file())
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom = folder/'headless', folder/'rom'
            executable.write_bytes(b'test')
            rom.write_bytes(b'test')

            def run(args, cwd, env, stdout, **kwargs):
                self.assertEqual(env['ASAN_OPTIONS'], 'detect_leaks=1')
                stdout.write(sample)
                return type('Result', (), {'returncode': 0})()

            for sample, expected in [
                ('GE_STAGE direct launch: dam\nframe limit reached: frames=900', True),
                ('GE_STAGE direct launch: dam\nframe limit reached: frames=900\n'
                 '==1==ERROR: LeakSanitizer: detected memory leaks', False),
            ]:
                with patch.object(audit, 'MISSIONS', ('dam',)), \
                        patch.object(audit.subprocess, 'run', side_effect=run), redirect_stdout(StringIO()):
                    status = audit.mission_smoke(executable, rom, folder/'results.json', 900, 1, leaks=True)
                self.assertEqual(status, 0 if expected else 1)


VIDEO_LOG = ('GE_STAGE direct launch: dam\nge: video: window + GL context up\n'
             'ge: frame limit reached: frames=1800 gfxtasks={pictures}\n')


class VideoSmokeTests(unittest.TestCase):
    """`--mission-smoke ... --video` runs the missions on a GE_VIDEO executable offscreen, as
    lp64_play.py run --video runs its cases (LP64-006 Task 10)."""

    def video_smoke(self, pictures, extra=()):
        """Runs the one-mission smoke through main() with --video (and EXTRA arguments) on a child
        that draws PICTURES; returns the status, the mission's record and the child's environment,
        folder and timeout."""
        seen = {}

        def run(args, cwd, env, stdout, timeout, **kwargs):
            player_ini = Path(cwd)/'home'/audit.PLAYER_FOLDER/'midas.ini'
            seen.update(env=env, ini=(Path(cwd)/'midas.ini').read_text(), folder=Path(cwd), timeout=timeout,
                        program=Path(args[0]), player_ini=player_ini.read_text() if player_ini.is_file() else None)
            stdout.write(VIDEO_LOG.format(pictures=pictures))
            return type('Result', (), {'returncode': 0})()

        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            (folder/'video').write_bytes(b'test')
            (folder/'rom').write_bytes(b'test')
            argv = ['audit_buffers.py', '--mission-smoke', str(folder/'video'), '--rom', str(folder/'rom'),
                    '--video', '--frames', '1800', '--jobs', '1', '--output', str(folder/'results.json'), *extra]
            with patch.object(audit, 'MISSIONS', ('dam',)), patch.object(audit.subprocess, 'run', side_effect=run), \
                    patch('sys.argv', argv), redirect_stdout(StringIO()):
                status = audit.main()
            record = json.loads((folder/'results.json').read_text())[0]
        return status, record, seen

    def test_in_place_runs_the_executable_where_it_is(self):
        # Act
        _, _, copied = self.video_smoke(pictures=1800)
        _, _, in_place = self.video_smoke(pictures=1800, extra=('--in-place',))

        # Assert: a copy linked into the mission's folder, or the given file itself
        self.assertEqual(copied['program'].parent, copied['folder'])
        self.assertEqual(in_place['program'].name, 'video')
        self.assertNotEqual(in_place['program'].parent, in_place['folder'])

    def test_in_place_gives_a_bundled_game_its_settings_in_the_players_folder(self):
        # Act
        _, _, copied = self.video_smoke(pictures=1800)
        _, _, in_place = self.video_smoke(pictures=1800, extra=('--in-place',))

        # Assert
        self.assertIsNone(copied['player_ini'])
        self.assertEqual(in_place['player_ini'], lp64_play_run.WINDOWED_INI)

    def test_a_visible_smoke_on_a_mac_shows_its_window(self):
        # Arrange: a macOS host's variables, whatever host the test runs on
        mac = lp64_play_run.host_video_variables('darwin')

        # Act
        with patch.object(lp64_play_run, 'VIDEO_VARIABLES', mac):
            _, _, hidden = self.video_smoke(pictures=1800)
            _, _, shown = self.video_smoke(pictures=1800, extra=('--visible',))

        # Assert: the two variables that hide the window are gone, and nothing else changed
        self.assertEqual((hidden['env']['GE_WINDOW_HIDDEN'], hidden['env']['SDL_MAC_BACKGROUND_APP']), ('1', '1'))
        self.assertNotIn('GE_WINDOW_HIDDEN', shown['env'])
        self.assertNotIn('SDL_MAC_BACKGROUND_APP', shown['env'])
        self.assertEqual((shown['env']['SDL_VIDEODRIVER'], shown['env']['GE_WINDOW']), ('cocoa', '640x480'))

    def test_a_video_mission_on_the_host_leaves_the_render_thread_to_the_game(self):
        # Act
        _, _, seen = self.video_smoke(pictures=1800)

        # Assert
        self.assertNotIn('GE_RENDERTHREAD', seen['env'])

    def test_visible_without_video_is_refused(self):
        # Arrange
        argv = ['audit_buffers.py', '--mission-smoke', 'exe', '--rom', 'rom', '--visible', '--output', 'out.json']

        # Act
        with patch('sys.argv', argv), redirect_stdout(StringIO()), redirect_stderr(StringIO()) as err:
            with self.assertRaises(SystemExit) as stop:
                audit.main()

        # Assert
        self.assertEqual(stop.exception.code, 2)
        self.assertIn('--visible needs --video', err.getvalue())

    def test_video_smoke_sets_the_hosts_video_variables(self):
        # Arrange
        expected = lp64_play_run.VIDEO_VARIABLES

        # Act
        _, _, seen = self.video_smoke(pictures=1800)

        # Assert
        self.assertEqual({name: seen['env'][name] for name in expected}, expected)
        self.assertEqual((Path(seen['env']['HOME']).parent, Path(seen['env']['GE_ICON_CACHE_DIR']).parent),
                         (seen['folder'], seen['folder']))
        self.assertEqual(seen['ini'], lp64_play_run.WINDOWED_INI)

    def test_video_smoke_limits_each_mission_by_its_frames(self):
        # Act
        _, _, seen = self.video_smoke(pictures=1800)

        # Assert
        self.assertEqual(seen['timeout'], lp64_play_run.timeout_seconds(1800))

    def test_video_smoke_fails_under_thirty_pictures(self):
        # Act
        results = [self.video_smoke(pictures)[:2] for pictures in (29, 30)]

        # Assert
        self.assertEqual([(status, record['passed']) for status, record in results], [(1, False), (0, True)])

    def test_video_smoke_fails_a_mission_past_its_limit(self):
        # Arrange: the child is still drawing when its wall-clock limit runs out
        def run(args, cwd, env, stdout, timeout, **kwargs):
            stdout.write('GE_STAGE direct launch: dam\nge: video: window + GL context up\n')
            raise audit.subprocess.TimeoutExpired(args, timeout)

        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            (folder/'video').write_bytes(b'test')
            (folder/'rom').write_bytes(b'test')
            printed = StringIO()

            # Act
            with patch.object(audit, 'MISSIONS', ('dam',)), patch.object(audit.subprocess, 'run', side_effect=run), \
                    redirect_stdout(printed):
                status = audit.mission_smoke(folder/'video', folder/'rom', folder/'results.json', 1800, 1,
                                             video=True)
            record = json.loads((folder/'results.json').read_text())[0]

        # Assert
        self.assertEqual((status, record['passed'], record['exit']), (1, False, None))
        self.assertIn('dam: FAIL (timed out after 270 s)', printed.getvalue())


CLEAN_LOG = 'GE_STAGE direct launch: dam\nframe limit reached: frames=900\n'
POOL_LINE = 'ge: lp64: pool "room memory" exhausted (request 65536 bytes)'
REFUSAL_LINE = 'ge: lp64: cannot convert models "GtriggerZ": too large'


class RefusalLineTests(unittest.TestCase):
    """A 64-bit pool report or converter refusal (LP64-004 Task 2) fails the mission whatever its
    exit status, and the record names the first such line."""

    def smoke(self, sample, returncode=0):
        """Runs the one-mission smoke on SAMPLE as the log of a child that exits RETURNCODE; returns
        the status, the mission's record and what the smoke printed."""
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom = folder/'headless', folder/'rom'
            executable.write_bytes(b'test')
            rom.write_bytes(b'test')

            def run(args, cwd, env, stdout, **kwargs):
                stdout.write(sample)
                return type('Result', (), {'returncode': returncode})()

            printed = StringIO()
            with patch.object(audit, 'MISSIONS', ('dam',)), \
                    patch.object(audit.subprocess, 'run', side_effect=run), redirect_stdout(printed):
                status = audit.mission_smoke(executable, rom, folder/'results.json', 900, 1)
            record = json.loads((folder/'results.json').read_text())[0]
        return status, record, printed.getvalue()

    def test_pool_line_fails_the_mission_naming_the_line(self):
        # Arrange
        sample = CLEAN_LOG + POOL_LINE + '\n' + POOL_LINE.replace('65536', '128') + '\n'

        # Act
        status, record, printed = self.smoke(sample)

        # Assert
        self.assertEqual((status, record['passed'], record['refusal']), (1, False, POOL_LINE))
        self.assertIn('dam: FAIL (' + POOL_LINE + ')', printed)

    def test_refused_conversion_fails_the_mission(self):
        # Arrange
        sample = CLEAN_LOG + REFUSAL_LINE + '\n'

        # Act
        status, record, _ = self.smoke(sample)

        # Assert
        self.assertEqual((status, record['passed'], record['refusal']), (1, False, REFUSAL_LINE))

    def test_clean_log_passes(self):
        # Act
        status, record, printed = self.smoke(CLEAN_LOG)

        # Assert
        self.assertEqual((status, record['passed'], record['refusal']), (0, True, None))
        self.assertIn('dam: PASS', printed)

    def test_informational_lp64_lines_pass(self):
        # Arrange: the reading of owner decision 3 (FORK-089, LP64-004 task 16): every 64-bit run
        # prints these, and none fails a mission
        informational = ('ge: lp64: address space OK: executable image 0x5555 stack 0x7fff\n'
                         'ge: lp64: audio bank sfxctl: 16448 bytes of run-time records\n'
                         'ge: lp64: audio bank instrumentsctl: 10520 bytes of run-time records\n'
                         'ge: lp64: music sequence table musicsampletbl: 63 sequences, 1016 bytes\n'
                         'ge: lp64: bg tables bg/bg_dam_all_p.seg: 139 room records, 195 portal entries, '
                         '8688 bytes of the stage pool\n')

        # Act
        status, record, _ = self.smoke(CLEAN_LOG + informational)

        # Assert
        self.assertEqual((status, record['passed']), (0, True))

    def test_each_failing_lp64_line_fails_the_mission(self):
        # Arrange: the lines a run that exits 0 can still print. The others end the process with a
        # non-zero status, which fails the mission without a marker: `stopping:` (exit 5), the
        # address check's lines (exit 4), `converter scratch` and `converter map: cannot reserve`
        # (EXIT_FAILURE). `converter map: a second map` is followed by the `cannot convert` line.
        failing = (POOL_LINE, REFUSAL_LINE)
        results = []

        # Act
        for line in failing:
            status, record, _ = self.smoke(CLEAN_LOG + line + '\n')
            results.append((status, record['passed'], record['refusal']))

        # Assert
        self.assertEqual(results, [(1, False, line) for line in failing])

    def test_an_unknown_lp64_line_fails_the_mission(self):
        # Arrange: a kind on no informational list, printed by a run that still exits 0
        unknown = 'ge: lp64: converter map: a second map while one is in use'

        # Act
        status, record, printed = self.smoke(CLEAN_LOG + unknown + '\n')

        # Assert
        self.assertEqual((status, record['passed'], record['refusal']), (1, False, unknown))
        self.assertIn('dam: FAIL (' + unknown + ')', printed)

    def test_each_informational_kind_passes_alone(self):
        # Arrange: one line of each kind the informational list names, the oracle build's included
        kinds = ('ge: lp64: address space OK: executable image 0x5555 stack 0x7fff',
                 'ge: lp64: audio bank sfxctl: 16448 bytes of run-time records',
                 'ge: lp64: audio bank instrumentsctl: 10520 bytes of run-time records',
                 'ge: lp64: music sequence table musicsampletbl: 63 sequences, 1016 bytes',
                 'ge: lp64: bg tables bg/bg_dam_all_p.seg: 139 room records, 195 portal entries, '
                 '8688 bytes of the stage pool',
                 'ge: lp64: oracle: models: 512 files, 0 differ',
                 'ge: lp64: oracle: text banks LdamE identical (4096 bytes)',
                 'ge: lp64: oracle: stan sweep: the ROM holds 27 stan files')
        results = []

        # Act
        for line in kinds:
            status, record, _ = self.smoke(CLEAN_LOG + line + '\n')
            results.append((line, status, record['passed']))

        # Assert
        self.assertEqual(results, [(line, 0, True) for line in kinds])

    def test_a_stop_fails_the_mission_by_its_exit_status(self):
        # Arrange
        stop = 'ge: lp64: stopping: asset class "models" is marked unconverted in this build\n'

        # Act
        status, record, _ = self.smoke('GE_STAGE direct launch: dam\n' + stop, returncode=5)

        # Assert
        self.assertEqual((status, record['passed'], record['exit']), (1, False, 5))

    def test_markers_are_the_boot_checks(self):
        # Act
        markers = audit.REFUSAL_MARKERS

        # Assert
        self.assertIs(markers, audit.lp64_boot.REFUSAL_MARKERS)


class SimulatorTests(unittest.TestCase):
    """With IRONSIGHTS_TVOS_SIMULATOR set, each mission runs in a stand-in simulator (TV-001 Task 3)."""

    def test_each_mission_spawns_its_own_copy_in_the_simulator(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom = folder/'headless', folder/'rom'
            executable.write_text('#!/bin/sh\nprintf "GE_STAGE direct launch: %s\\nframe limit reached: '
                                  'frames=%s\\n" "$GE_STAGE" "$GE_FRAMES"\n')
            executable.chmod(0o755)
            rom.write_bytes(b'test')
            with patch.object(audit, 'MISSIONS', ('dam', 'facility')), FakeSimulator() as simulator, \
                    redirect_stdout(StringIO()):
                # Act
                status = audit.mission_smoke(executable, rom, folder/'results.json', 600, 2)
                spawns = simulator.spawns()
        # Assert
        self.assertEqual(status, 0)
        self.assertEqual(sorted(spawn['env']['GE_STAGE'] for spawn in spawns), ['dam', 'facility'])
        for spawn in spawns:
            self.assertEqual(spawn['argv'][:3], ['simctl', 'spawn', UDID])
            self.assertNotEqual(Path(spawn['argv'][3]), executable.resolve())
            self.assertEqual(spawn['env']['GE_ROM'], str(rom.resolve()))

    def test_a_video_mission_gets_the_run_variables_and_none_of_the_hosts_display(self):
        # Arrange: a macOS host's variables, whatever host the test runs on (TV-002 Task 5)
        mac = lp64_play_run.host_video_variables('darwin')
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom, log = folder/'video', folder/'rom', folder/'log'
            log.write_text(VIDEO_LOG.format(pictures=40))
            executable.write_text(f'#!/bin/sh\ncat "{log}"\n')
            executable.chmod(0o755)
            rom.write_bytes(b'test')
            with patch.object(audit, 'MISSIONS', ('dam',)), patch.object(lp64_play_run, 'VIDEO_VARIABLES', mac), \
                    FakeSimulator() as simulator, redirect_stdout(StringIO()):
                # Act
                status = audit.mission_smoke(executable, rom, folder/'results.json', 1800, 1, video=True)
                spawn = simulator.spawns()[0]
        # Assert
        self.assertEqual(status, 0)
        for name in ('GE_WINDOW', 'GE_NOINPUT', 'GE_TICKHZ', 'HOME', 'GE_ICON_CACHE_DIR'):
            self.assertIn(name, spawn['env'])
        for name in ('SDL_VIDEODRIVER', 'GE_WINDOW_HIDDEN', 'SDL_MAC_BACKGROUND_APP'):
            self.assertNotIn(name, spawn['env'])

    def test_a_video_mission_in_the_simulator_draws_on_the_render_thread(self):
        # Arrange: the simulator draws in software, about 2 s a mission frame; with the render thread
        # on the game keeps time and draws what it can (TV-002 Task 5, the owner's choice)
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            executable, rom, log = folder/'video', folder/'rom', folder/'log'
            log.write_text(VIDEO_LOG.format(pictures=40))
            executable.write_text(f'#!/bin/sh\ncat "{log}"\n')
            executable.chmod(0o755)
            rom.write_bytes(b'test')
            with patch.object(audit, 'MISSIONS', ('dam',)), FakeSimulator() as simulator, \
                    redirect_stdout(StringIO()):
                # Act
                audit.mission_smoke(executable, rom, folder/'results.json', 1800, 1, video=True)
                spawn = simulator.spawns()[0]
        # Assert
        self.assertEqual(spawn['env'].get('GE_RENDERTHREAD'), '1')



class IconStageTests(unittest.TestCase):
    """TV-004 Task 3: on tvOS the in-process icon stage plays its own stage before the title, so a
    run taken over by it prints the launch and the frame limit without playing the mission."""

    def test_icon_stage_run_fails(self):
        # Arrange
        sample = CLEAN_LOG + 'ge: icons: preparing in process before the title\n'
        # Act
        status, record, printed = RefusalLineTests.smoke(self, sample)
        # Assert
        self.assertEqual((status, record['passed']), (1, False))
        self.assertIn('dam: FAIL (icon stage took the run)', printed)

    def test_mission_verdict_passes_a_clean_run(self):
        # Act
        passed, reason = audit.mission_verdict(0, CLEAN_LOG, 900)
        # Assert
        self.assertEqual((passed, reason), (True, None))

    def test_mission_verdict_names_the_icon_stage(self):
        # Act
        verdict = audit.mission_verdict(0, CLEAN_LOG + audit.ICON_STAGE_LINE + ' before the title\n', 900)
        # Assert
        self.assertEqual(verdict, (False, 'icon stage took the run'))


if __name__ == '__main__':
    unittest.main()
