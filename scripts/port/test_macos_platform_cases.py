"""ROM-free tests for macos_platform_cases.py: how the platform check's cases read a game's log,
the stand-in bundle and the local fixture the download case runs, on fake logs (no game is
started)."""
import importlib.util
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import urllib.request

spec = importlib.util.spec_from_file_location('macos_platform_cases',
                                              Path(__file__).with_name('macos_platform_cases.py'))
cases = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cases)

ROOT = '/Users/me/home é テスト/Library/Application Support/Iron Sights/'
MADE = f'ge: root: made {ROOT}\n'
NAMED = f'ge: root: {ROOT}\n'
PLAYED = ('ge: wrote default midas.ini\nge: GE_STAGE direct launch: levelid=33 diff=0\n'
          'ge: frame limit reached: frames=300 gfxtasks=290\n')
NO_ROM = 'ge: romdata: NO ROM - tried argv[1], --rom-file, GE_ROM\n'


class RootOf(unittest.TestCase):
    def test_root_line_names_the_folder(self):
        # Act
        root = cases.root_of('ge007 pc port: booting\n' + MADE + NAMED + PLAYED)

        # Assert
        self.assertEqual(root, ROOT)

    def test_a_cwd_root_names_none(self):
        # Act
        root = cases.root_of('ge: root: (cwd)\n')

        # Assert
        self.assertIsNone(root)

    def test_the_made_line_is_not_the_root(self):
        # Act
        root = cases.root_of(MADE)

        # Assert
        self.assertIsNone(root)


class MadePaths(unittest.TestCase):
    def test_made_line_names_the_folder(self):
        # Act
        paths = cases.made_paths(MADE + NAMED)

        # Assert
        self.assertEqual(paths, [ROOT])

    def test_no_made_line_names_nothing(self):
        # Act
        paths = cases.made_paths(NAMED + PLAYED)

        # Assert
        self.assertEqual(paths, [])


class RootProblems(unittest.TestCase):
    def test_the_root_made_once_passes(self):
        # Act
        problems = cases.root_problems(MADE + NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, [])

    def test_another_root_is_named(self):
        # Act
        problems = cases.root_problems('ge: root: /Applications/Iron Sights.app/Contents/MacOS/\n',
                                          Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, [f"root '/Applications/Iron Sights.app/Contents/MacOS/', expected '{ROOT}'"])

    def test_a_made_line_on_a_second_run_fails(self):
        # Act
        problems = cases.root_problems(MADE + NAMED, Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, ['1 "ge: root: made" line(s), expected 0'])

    def test_a_missing_made_line_fails(self):
        # Act
        problems = cases.root_problems(NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, ['0 "ge: root: made" line(s), expected 1'])


LAUNCHED = 'ge: GE_STAGE direct launch: levelid=33 diff=0\n'


SHADER_HITCH = ('ge: hitch: 99.1 ms frame (stage 33, tick60, render thread on) | render: gl 1.0 swap 1.0 lim 0.0 '
                'idle 0.0 | sim: longest 1.0 ms, pacer 0.0 ms, 1 tick(s) | draws 90 | shaders 18 (20.6 ms)\n')


OTHER_HITCH = ('ge: hitch: 40.2 ms frame (stage 33, tick60, render thread on) | render: gl 1.0 swap 1.0 lim 0.0 '
               'idle 0.0 | sim: longest 1.0 ms, pacer 0.0 ms, 1 tick(s) | draws 90 | tex 3 (9.1 ms)\n')


def seeded(copied: int) -> str:
    return (f'ge: root: {copied} default file(s) copied\n'
            'ge: input: 183 mappings from gamecontrollerdb.txt\n'
            f'ge: shaders: {cases.base_shader_count()} from shaders_base.txt + 0 from shaders.txt, '
            'compiling them ahead of use\n')


class CopiedCount(unittest.TestCase):
    def test_the_copied_line_gives_the_count(self):
        # Act and assert
        self.assertEqual(cases.copied_count(NAMED + seeded(4)), 4)

    def test_no_copied_line_gives_none(self):
        # Act and assert
        self.assertIsNone(cases.copied_count(NAMED + PLAYED))


class ShaderHitches(unittest.TestCase):
    def test_a_shader_hitch_in_dam_is_named(self):
        # Act
        hitches = cases.shader_hitches(NAMED + LAUNCHED + OTHER_HITCH + SHADER_HITCH)

        # Assert
        self.assertEqual(hitches, [SHADER_HITCH.rstrip('\n')])

    def test_a_shader_hitch_on_the_title_is_not_dams(self):
        # Act
        hitches = cases.shader_hitches(NAMED + SHADER_HITCH + LAUNCHED + OTHER_HITCH)

        # Assert
        self.assertEqual(hitches, [])


class DefaultsProblems(unittest.TestCase):
    def test_a_seeded_run_passes(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4) + LAUNCHED + OTHER_HITCH, copied=4, played=True)

        # Assert
        self.assertEqual(problems, [])

    def test_another_count_fails(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4), copied=0, played=False)

        # Assert
        self.assertEqual(problems, ['4 default file(s) copied, expected 0'])

    def test_a_run_without_the_shader_list_fails(self):
        # Act
        problems = cases.defaults_problems(
            NAMED + 'ge: root: 4 default file(s) copied\nge: input: 183 mappings from gamecontrollerdb.txt\n',
            copied=4, played=True)

        # Assert
        self.assertEqual(problems, [f'no line: ge: shaders: {cases.base_shader_count()} from shaders_base.txt'])

    def test_a_shader_hitch_in_dam_fails(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4) + LAUNCHED + SHADER_HITCH, copied=4, played=True)

        # Assert
        self.assertEqual(problems, ['Dam compiled shaders during play: ' + SHADER_HITCH.rstrip('\n')])

    def test_an_unplayed_run_needs_only_the_count(self):
        # Act
        problems = cases.defaults_problems(NAMED + 'ge: root: 4 default file(s) copied\n' + NO_ROM, copied=4,
                                              played=False)

        # Assert
        self.assertEqual(problems, [])


class BaseShaderCount(unittest.TestCase):
    def test_the_list_has_one_shader_a_line(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas shaders ') as temporary:
            shaders = Path(temporary)/'shaders_base.txt'
            shaders.write_text('0000000100000002 00000003\n0000000400000005 00000006\n'
                               '0000000700000008 00000009\n', encoding='ascii')

            # Act
            count = cases.base_shader_count(shaders)

        # Assert
        self.assertEqual(count, 3)

    def test_an_apple_tv_border_program_is_not_one_a_mac_loads(self):
        # Arrange: the second line's options have the grown-glyph border bit (FORK-123)
        with tempfile.TemporaryDirectory(prefix='midas shaders ') as temporary:
            shaders = Path(temporary)/'shaders_base.txt'
            shaders.write_text('0000000001081000 10000001\n0000000001081000 10010001\n', encoding='ascii')

            # Act
            count = cases.base_shader_count(shaders)

        # Assert
        self.assertEqual(count, 1)


DATA = '/Users/me/home e/Library/Application Support/Iron Sights/Data'


class NoRomMessageProblems(unittest.TestCase):
    def test_a_message_naming_the_folder_passes(self):
        # Arrange
        log = NO_ROM + f'ge: romdata: No GoldenEye 007 ROM found.\n\nLooked in:\n{DATA}\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, [])

    def test_a_message_naming_another_folder_fails(self):
        # Arrange
        log = NO_ROM + f'ge: romdata: No GoldenEye 007 ROM found.\n\nLooked in:\n{DATA}/Saves\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, [f'the message does not name {DATA}'])

    def test_a_message_offering_to_take_a_dragged_rom_fails(self):
        # Arrange
        log = NO_ROM + f'Looked in:\n{DATA}\n\nYou can also drag one onto the game.\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, ['the message offers to take a ROM dragged onto the game'])


class UnwritableProblems(unittest.TestCase):
    def test_the_not_writable_line_naming_the_root_passes(self):
        # Arrange
        log = NAMED + ('ge: midas.ini: the game folder is not writable, settings will not be saved '
                       f'({ROOT})\n')

        # Act and assert
        self.assertEqual(cases.unwritable_problems(log, Path(ROOT)), [])

    def test_a_run_without_it_fails(self):
        # Act
        problems = cases.unwritable_problems(NAMED + PLAYED, Path(ROOT))

        # Assert
        self.assertEqual(problems, ['no line: ge: midas.ini: the game folder is not writable'])

    def test_a_line_that_does_not_name_the_root_fails(self):
        # Arrange
        log = NAMED + 'ge: midas.ini: the game folder is not writable, settings will not be saved\n'

        # Act
        problems = cases.unwritable_problems(log, Path(ROOT))

        # Assert
        self.assertEqual(problems, [f'the line does not name {ROOT}'])


class Bundle(unittest.TestCase):
    def test_the_stand_in_bundle_holds_the_game_and_the_defaults(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas platform ') as temporary:
            folder = Path(temporary)
            game = folder/'IronSights'
            game.write_bytes(b'stand-in')

            # Act
            target = cases.make_bundle(game, folder/'out')

            # Assert
            resources = folder/'out/Iron Sights.app/Contents/Resources'
            self.assertEqual(target, folder/'out/Iron Sights.app/Contents/MacOS/IronSights')
            self.assertEqual(target.read_bytes(), b'stand-in')
            self.assertEqual(sorted(str(path.relative_to(resources)) for path in resources.rglob('*.txt')),
                             ['Data/shaders_base.txt', 'gamecontrollerdb.txt', 'gamecontrollerdefault.txt',
                              'midas_ini_help.txt'])


class DownloadProblems(unittest.TestCase):
    def test_a_run_with_no_updater_line_and_no_request_passes(self):
        # Act
        problems = cases.download_problems(PLAYED, [])

        # Assert
        self.assertEqual(problems, [])

    def test_an_updater_line_fails(self):
        # Arrange
        log = PLAYED + 'ge: update: a local build never updates; this copy cannot update itself\n'

        # Act
        problems = cases.download_problems(log, [])

        # Assert
        self.assertEqual(problems,
                         ['the updater ran: ge: update: a local build never updates; this copy cannot update itself'])

    def test_each_request_is_named(self):
        # Act
        problems = cases.download_problems(PLAYED, ['/GoldenEye.htc'])

        # Assert
        self.assertEqual(problems, ['the fixture was asked for /GoldenEye.htc'])


class Fixture(unittest.TestCase):
    def test_a_request_is_answered_and_listed(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas fixture ') as temporary:
            with cases.fixture(Path(temporary)) as (base, requests):
                opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

                # Act
                with opener.open(f'{base}/ok', timeout=10) as answer:
                    body = answer.read()
                listed = requests.read_text(encoding='utf-8').split()

        # Assert
        self.assertEqual((body, listed), (b'Iron Sights fixture body\n', ['/ok']))

    def test_the_server_is_stopped_on_leaving(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas fixture ') as temporary:
            with cases.fixture(Path(temporary)) as (base, _):
                pass
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

            # Act and assert
            with self.assertRaises(OSError):
                opener.open(f'{base}/ok', timeout=10)


PROGRAM = Path('/Users/me/build/mac/platform/case j/Iron Sights.app/Contents/MacOS/IronSights')
LSAPPINFO = (' 1) "Finder" ASN:0x0-0x43043: \n'
             '    pid = 907 token=[sess=100002 pid=907] type="Foreground" flavor=3 Version="15.0" \n'
             ' 2) "IronSights" ASN:0x0-0x99099: \n'
             '    pid = 4242 token=[sess=100002 pid=4242] !signalled type="UIElement" flavor=3 Version=[ NULL ] \n')


class AppTypes(unittest.TestCase):
    def test_each_listed_process_has_its_type(self):
        # Act
        types = cases.app_types(LSAPPINFO)

        # Assert
        self.assertEqual(types, {907: 'Foreground', 4242: 'UIElement'})


class OwnProcesses(unittest.TestCase):
    def test_the_game_and_its_worker_are_found(self):
        # Arrange
        listing = (f'  100 {PROGRAM}\n'
                   f'  101 {PROGRAM}\n'
                   '  102 /Applications/Iron Sights.app/Contents/MacOS/IronSights\n'
                   f'  103 {PROGRAM}-other --flag\n')

        # Act
        pids = cases.own_processes(PROGRAM, listing)

        # Assert
        self.assertEqual(pids, [100, 101])

    def test_the_crash_helper_the_game_started_is_found(self):
        # Arrange: MAC-005's helper, named bare with the game's pid first, as ps shows it
        listing = (f'  100 {PROGRAM}\n'
                   '  104 sentry-crash 100 20b195300 5 8 4\n'
                   '  105 sentry-crash 7 20b195300 5 8 4\n')

        # Act
        pids = cases.own_processes(PROGRAM, listing)

        # Assert
        self.assertEqual(pids, [100, 104])

    def test_arguments_after_the_program_are_allowed(self):
        # Act
        pids = cases.own_processes(PROGRAM, f'  100 {PROGRAM} --rom-file x\n')

        # Assert
        self.assertEqual(pids, [100])


class ForegroundProblems(unittest.TestCase):
    def test_a_foreground_type_fails(self):
        # Act
        problems = cases.foreground_problems({'UIElement', 'Foreground'})

        # Assert
        self.assertEqual(problems, [cases.FOREGROUND_PROBLEM])

    def test_background_types_pass(self):
        # Act
        problems = cases.foreground_problems({'UIElement', 'BackgroundOnly'})

        # Assert
        self.assertEqual(problems, [])


OTOOL_VIDEO = ('/g/IronSights:\n\t/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib (compatibility version 3201.0.0)\n'
               '\t/System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation\n')
OTOOL_HEADLESS = ('/g/IronSights:\n\t/System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation\n'
                  '\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0)\n')


class LinksSdl(unittest.TestCase):
    def test_a_video_build_links_sdl2(self):
        # Act and assert
        self.assertTrue(cases.links_sdl(OTOOL_VIDEO))

    def test_a_headless_build_does_not(self):
        # Act and assert
        self.assertFalse(cases.links_sdl(OTOOL_HEADLESS))


class IsVideoBuild(unittest.TestCase):
    def refusal_for(self, error: Exception) -> str:
        with mock.patch.object(cases.subprocess, 'run', side_effect=error):
            with self.assertRaises(cases.Refusal) as raised:
                cases.is_video_build(Path('/g/IronSights'))
        return str(raised.exception)

    def test_no_otool_is_a_refusal(self):
        # Act
        message = self.refusal_for(FileNotFoundError(2, 'No such file or directory', 'otool'))

        # Assert
        self.assertTrue(message.startswith('otool -L could not read /g/IronSights, so whether it is a video build '
                                           'is not known: '))

    def test_a_failing_otool_is_a_refusal(self):
        # Act
        message = self.refusal_for(subprocess.CalledProcessError(1, ['otool', '-L', '/g/IronSights']))

        # Assert
        self.assertIn('returned non-zero exit status 1', message)

    def test_an_otool_that_does_not_answer_is_a_refusal(self):
        # Act
        message = self.refusal_for(subprocess.TimeoutExpired(['otool', '-L', '/g/IronSights'], 30))

        # Assert
        self.assertIn('timed out after 30 seconds', message)

    def test_an_otool_listing_is_read(self):
        # Arrange
        answer = subprocess.CompletedProcess(['otool'], 0, stdout=OTOOL_VIDEO)

        # Act
        with mock.patch.object(cases.subprocess, 'run', return_value=answer):
            video = cases.is_video_build(Path('/g/IronSights'))

        # Assert
        self.assertTrue(video)


class WatchProblems(unittest.TestCase):
    def test_a_played_video_run_listed_in_the_background_passes(self):
        # Act and assert
        self.assertEqual(cases.watch_problems(frozenset({'UIElement'}), None, video=True, played=True), [])

    def test_a_foreground_listing_fails(self):
        # Act
        problems = cases.watch_problems(frozenset({'Foreground'}), None, video=True, played=True)

        # Assert
        self.assertEqual(problems, [cases.FOREGROUND_PROBLEM])

    def test_a_played_video_run_never_listed_fails(self):
        # Act
        problems = cases.watch_problems(frozenset(), None, video=True, played=True)

        # Assert
        self.assertEqual(problems, [cases.NEVER_LISTED_PROBLEM])

    def test_a_video_run_that_stopped_before_playing_need_not_be_listed(self):
        # Act and assert
        self.assertEqual(cases.watch_problems(frozenset(), None, video=True, played=False), [])

    def test_a_headless_run_need_not_be_listed(self):
        # Act and assert
        self.assertEqual(cases.watch_problems(frozenset(), None, video=False, played=True), [])

    def test_a_watch_error_is_a_problem(self):
        # Act
        problems = cases.watch_problems(frozenset(), 'lsappinfo could not be asked: gone', video=True, played=True)

        # Assert
        self.assertEqual(problems, ['lsappinfo could not be asked: gone'])


class WatchSample(unittest.TestCase):
    def stand_in(self, name, function):
        original = getattr(cases, name)
        setattr(cases, name, function)
        self.addCleanup(setattr, cases, name, original)

    def test_a_headless_watch_never_asks_lsappinfo(self):
        # Arrange
        def refuse(pids):
            raise AssertionError('lsappinfo was asked')
        self.stand_in('listed_types', refuse)
        self.stand_in('processes_of', lambda program: [1])
        watch = cases.Watch(Path('/g/IronSights'), video=False)

        # Act
        watch.sample()

        # Assert
        self.assertEqual((watch.types, watch.maybe_error), (set(), None))

    def test_a_failing_lsappinfo_becomes_a_problem(self):
        # Arrange
        def fail(pids):
            raise FileNotFoundError('lsappinfo')
        self.stand_in('listed_types', fail)
        self.stand_in('processes_of', lambda program: [1])
        watch = cases.Watch(Path('/g/IronSights'), video=True)

        # Act
        watch.sample()

        # Assert
        self.assertEqual(watch.maybe_error, 'lsappinfo could not be asked: lsappinfo')

    def test_a_sample_collects_the_types(self):
        # Arrange
        self.stand_in('listed_types', lambda pids: {'UIElement'})
        self.stand_in('processes_of', lambda program: [1])
        watch = cases.Watch(Path('/g/IronSights'), video=True)

        # Act
        watch.sample()

        # Assert
        self.assertEqual(watch.types, {'UIElement'})


IGNORES_SIGTERM = ('import signal, time\n'
                   'signal.signal(signal.SIGTERM, signal.SIG_IGN)\n'
                   'print("ready", flush=True)\n'
                   'time.sleep(60)\n')


class StopServer(unittest.TestCase):
    def test_a_server_that_ignores_sigterm_is_killed(self):
        # Arrange
        server = subprocess.Popen([sys.executable, '-c', IGNORES_SIGTERM], stdout=subprocess.PIPE)
        self.addCleanup(server.stdout.close)
        server.stdout.readline()

        # Act
        cases.stop_server(server, 0.5)

        # Assert
        self.assertEqual(server.returncode, -signal.SIGKILL)


class StrictCases(unittest.TestCase):
    def test_a_missing_module_registers_no_case(self):
        # Act
        registered = cases.strict_cases('macos_platform_no_such_cases')

        # Assert
        self.assertEqual(registered, ())

    def test_the_modules_cases_are_registered(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas strict ') as temporary:
            (Path(temporary)/'midas_fake_strict_cases.py').write_text(
                "CASES = (('z', 'a stand-in', None, False),)\n", encoding='ascii')
            sys.path.insert(0, temporary)
            self.addCleanup(sys.path.remove, temporary)

            # Act
            registered = cases.strict_cases('midas_fake_strict_cases')

        # Assert
        self.assertEqual(registered, (('z', 'a stand-in', None, False),))


if __name__ == '__main__':
    unittest.main()
