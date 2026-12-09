"""Tests for the tvOS simulator helper, scripts/port/tvos_sim.py (TV-001 Task 2).

The first classes replace `xcrun simctl` and `vtool` with fakes, so they run anywhere. The live class
builds a small probe for the tvOS simulator and runs it through the helper, as the harnesses will; it
boots the simulator only when it is shut down and shuts it down again afterwards, and skips with its
reason off a Mac with Xcode's tvOS simulator runtime.

    python3 scripts/port/test_tvos_sim.py
"""
import importlib.util
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location('tvos_sim', Path(__file__).with_name('tvos_sim.py'))
sim = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sim)

UDID = '89A12043-235B-4FF2-A342-D7934416321A'


def device(name: str, udid: str, state: str = 'Shutdown') -> dict:
    return {'name': name, 'udid': udid, 'state': state, 'isAvailable': True}


LISTING = {'devices': {
    'com.apple.CoreSimulator.SimRuntime.tvOS-26-1': [
        device('Apple TV 4K (3rd generation)', 'OLD-4K')],
    'com.apple.CoreSimulator.SimRuntime.tvOS-27-2': [
        device('Apple TV', 'HD'),
        device('Apple TV 4K (3rd generation)', 'GEN3'),
        device('Apple TV 4K (4th generation) (at 1080p)', 'GEN4-1080'),
        device('Apple TV 4K (4th generation)', UDID)],
    'com.apple.CoreSimulator.SimRuntime.iOS-27-2': [
        device('iPhone 18', 'PHONE')],
}}


def finished(code: int = 0, stdout: str = '') -> subprocess.CompletedProcess:
    return subprocess.CompletedProcess([], code, stdout, '')


class PickDevice(unittest.TestCase):
    def test_the_default_is_the_newest_runtimes_newest_apple_tv_4k_at_its_own_resolution(self):
        # Arrange / Act
        picked = sim.pick_device(LISTING, None)
        # Assert
        self.assertEqual(picked['udid'], UDID)

    def test_a_device_is_named_by_its_name_or_its_udid(self):
        # Arrange / Act / Assert
        self.assertEqual(sim.pick_device(LISTING, 'Apple TV')['udid'], 'HD')
        self.assertEqual(sim.pick_device(LISTING, 'GEN3')['udid'], 'GEN3')

    def test_no_apple_tv_is_an_error_that_says_so(self):
        # Arrange
        listing = {'devices': {'com.apple.CoreSimulator.SimRuntime.iOS-27-2': [device('iPhone 18', 'P')]}}
        # Act / Assert
        with self.assertRaisesRegex(sim.SimulatorError, 'no tvOS simulator'):
            sim.pick_device(listing, None)

    def test_an_unknown_name_is_an_error_that_names_it(self):
        # Arrange / Act / Assert
        with self.assertRaisesRegex(sim.SimulatorError, 'Apple Watch'):
            sim.pick_device(LISTING, 'Apple Watch')


class Launch(unittest.TestCase):
    def setUp(self):
        folder = Path(tempfile.mkdtemp(prefix='midas-tvos-launch-'))
        self.addCleanup(shutil.rmtree, folder)
        self.child = folder/'IronSights'
        self.child.write_bytes(b'')

    def test_without_the_variable_the_child_runs_on_the_host(self):
        # Arrange
        with mock.patch.dict(os.environ, {}, clear=False):
            os.environ.pop(sim.VARIABLE, None)
            # Act
            argv = sim.launch(self.child)
        # Assert
        self.assertEqual(argv, [str(self.child)])

    def test_with_the_variable_the_child_is_spawned_in_that_simulator_by_its_absolute_path(self):
        # Arrange
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}), \
                mock.patch.object(sim, 'build_platform', return_value='TVOSSIMULATOR'):
            # Act
            argv = sim.launch(Path(os.path.relpath(self.child)))
        # Assert
        self.assertEqual(argv, ['xcrun', 'simctl', 'spawn', UDID, str(self.child.resolve())])

    def test_a_child_built_for_another_platform_is_refused(self):
        # Arrange
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}), \
                mock.patch.object(sim, 'build_platform', return_value='MACOS'):
            # Act / Assert
            with self.assertRaisesRegex(sim.SimulatorError, 'MACOS'):
                sim.launch(self.child)

    def test_the_build_platform_is_read_from_vtools_output(self):
        # Arrange
        output = ('IronSights:\nLoad command 10\n      cmd LC_BUILD_VERSION\n  cmdsize 32\n'
                  ' platform TVOSSIMULATOR\n    minos 17.0\n      sdk 27.2\n')
        with mock.patch.object(sim.subprocess, 'run', return_value=finished(0, output)) as run:
            # Act
            found = sim.build_platform(Path('/tmp/a/IronSights'), 1.0)
        # Assert
        self.assertEqual(found, 'TVOSSIMULATOR')
        self.assertEqual(run.call_args.args[0][:2], ['vtool', '-show-build'])


class Environment(unittest.TestCase):
    def test_without_the_variable_the_environment_is_unchanged(self):
        # Arrange
        env = {'GE_ROM': '/r.z64', 'PATH': '/bin'}
        with mock.patch.dict(os.environ, {}, clear=False):
            os.environ.pop(sim.VARIABLE, None)
            # Act
            result = sim.environment(env)
        # Assert
        self.assertIs(result, env)

    def test_what_the_harness_set_or_changed_reaches_the_child_and_nothing_else(self):
        # Arrange
        host = {sim.VARIABLE: UDID, 'PATH': '/bin', 'HOME': '/Users/me', 'GE_OLD': 'dropped'}
        env = {'PATH': '/bin', 'HOME': '/tmp/home', 'GE_FRAMES': '600', 'ASAN_OPTIONS': 'detect_leaks=0'}
        with mock.patch.dict(os.environ, host, clear=True):
            # Act
            result = sim.environment(env)
        # Assert
        self.assertEqual(result['SIMCTL_CHILD_GE_FRAMES'], '600')
        self.assertEqual(result['SIMCTL_CHILD_HOME'], '/tmp/home')
        self.assertEqual(result['SIMCTL_CHILD_ASAN_OPTIONS'], 'detect_leaks=0')
        self.assertNotIn('SIMCTL_CHILD_PATH', result)
        self.assertNotIn('SIMCTL_CHILD_GE_OLD', result)
        self.assertEqual(result['PATH'], '/bin')

    def test_a_stale_simctl_child_variable_of_the_host_is_not_passed_on(self):
        # Arrange
        host = {sim.VARIABLE: UDID, 'SIMCTL_CHILD_GE_STAGE': '9'}
        with mock.patch.dict(os.environ, host, clear=True):
            # Act
            result = sim.environment(dict(host, GE_FRAMES='1'))
        # Assert
        self.assertNotIn('SIMCTL_CHILD_GE_STAGE', result)

    def test_a_relative_path_is_made_absolute_against_the_childs_folder(self):
        # Arrange
        folder = Path(tempfile.mkdtemp(prefix='midas-tvos-env-'))
        self.addCleanup(shutil.rmtree, folder)
        (folder/'route.txt').write_text('')
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}, clear=True):
            # Act
            result = sim.environment({'GE_INPUTPLAY': 'route.txt', 'GE_SEED': '1'}, cwd=folder)
        # Assert
        self.assertEqual(result['SIMCTL_CHILD_GE_INPUTPLAY'], str((folder/'route.txt').resolve()))
        self.assertEqual(result['SIMCTL_CHILD_GE_SEED'], '1')


    def test_the_child_sees_no_controller(self):
        # Arrange: the simulator gives the game a controller, and the game's prompts name its
        # buttons; a host's tool run has none (TV-002 Task 6)
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}, clear=True):
            # Act
            result = sim.environment({'GE_SEED': '1'})
        # Assert
        self.assertEqual(result['SIMCTL_CHILD_SDL_JOYSTICK_MFI'], '0')

    def test_a_harness_may_ask_for_a_controller(self):
        # Arrange
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}, clear=True):
            # Act
            result = sim.environment({'SDL_JOYSTICK_MFI': '1'})
        # Assert
        self.assertEqual(result['SIMCTL_CHILD_SDL_JOYSTICK_MFI'], '1')


class Status(unittest.TestCase):
    def test_simctls_signal_line_turns_128_plus_n_into_minus_n(self):
        # Arrange
        text = 'ge: boot\nChild process terminated with signal 11: Segmentation fault: 11\n'
        # Act / Assert
        self.assertEqual(sim.status(139, text), -11)

    def test_an_exit_status_above_128_without_the_line_is_left_alone(self):
        # Arrange / Act / Assert
        self.assertEqual(sim.status(139, 'the game chose 139\n'), 139)

    def test_a_line_naming_another_signal_is_not_believed(self):
        # Arrange / Act / Assert
        self.assertEqual(sim.status(139, 'Child process terminated with signal 6: Abort trap: 6\n'), 139)

    def test_ordinary_statuses_and_a_timeout_pass_through(self):
        # Arrange / Act / Assert
        self.assertEqual(sim.status(0, ''), 0)
        self.assertEqual(sim.status(5, ''), 5)
        self.assertIsNone(sim.status(None, ''))


PS_OUTPUT = """\
  101 /Library/Developer/PrivateFrameworks/CoreSimulator.framework/Versions/A/Resources/bin/simctl spawn U /midas-none/run/IronSights
  102 /midas-none/run/IronSights
  103 /midas-none/run/IronSights --flag
  104 /midas-none/run/IronSights2
  105 /midas-none/other/IronSights
"""


class End(unittest.TestCase):
    def test_only_processes_running_that_exact_executable_are_matched(self):
        # Arrange / Act
        found = sim.matching_pids(PS_OUTPUT, '/midas-none/run/IronSights')
        # Assert
        self.assertEqual(found, [102, 103])

    def test_a_leftover_copy_is_killed_until_it_is_gone(self):
        # Arrange
        listings = [PS_OUTPUT, '  101 /bin/zsh\n']
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}), \
                mock.patch.object(sim, 'process_listing', side_effect=listings), \
                mock.patch.object(sim.os, 'kill') as kill:
            # Act
            sim.end(Path('/midas-none/run/IronSights'))
        # Assert
        self.assertEqual(sorted(call.args[0] for call in kill.call_args_list), [102, 103])

    def test_a_copy_that_will_not_end_is_an_error(self):
        # Arrange
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}), \
                mock.patch.object(sim, 'process_listing', return_value=PS_OUTPUT), \
                mock.patch.object(sim.os, 'kill'), mock.patch.object(sim, 'END_SECONDS', 0.2):
            # Act / Assert
            with self.assertRaisesRegex(sim.SimulatorError, '102'):
                sim.end(Path('/midas-none/run/IronSights'))

    def test_without_the_variable_nothing_is_looked_at(self):
        # Arrange
        with mock.patch.dict(os.environ, {}, clear=False), \
                mock.patch.object(sim, 'process_listing') as listing:
            os.environ.pop(sim.VARIABLE, None)
            # Act
            sim.end(Path('/midas-none/run/IronSights'))
        # Assert
        listing.assert_not_called()


class RunChild(unittest.TestCase):
    def test_a_timed_out_child_is_ended_and_the_timeout_passes_on(self):
        # Arrange
        child = Path('/midas-none/run/IronSights')
        timeout = subprocess.TimeoutExpired(['xcrun'], 1)
        with mock.patch.object(sim.subprocess, 'run', side_effect=timeout), \
                mock.patch.object(sim, 'end') as end:
            # Act / Assert
            with self.assertRaises(subprocess.TimeoutExpired):
                sim.run_child(child, cwd=Path('/midas-none/run'), env={})
        end.assert_called_once_with(child)

    def test_where_names_the_simulator_only_while_the_variable_is_set(self):
        # Arrange / Act / Assert
        with mock.patch.dict(os.environ, {sim.VARIABLE: UDID}):
            self.assertEqual(sim.where(), f'tvOS simulator {UDID}')
        with mock.patch.dict(os.environ, {}, clear=False):
            os.environ.pop(sim.VARIABLE, None)
            self.assertEqual(sim.where(), '')


class FakeSimctl:
    """Stands in for `xcrun simctl`: answers the listing from a state, records every call."""

    def __init__(self, state: str):
        self.state = state
        self.calls: list[tuple[str, ...]] = []

    def __call__(self, *arguments: str, timeout: float = 0) -> subprocess.CompletedProcess:
        self.calls.append(arguments)
        if arguments[:1] == ('list',):
            listing = {'devices': {'com.apple.CoreSimulator.SimRuntime.tvOS-27-2': [
                device('Apple TV 4K (4th generation)', UDID, self.state)]}}
            return finished(0, json.dumps(listing))
        if arguments[:1] == ('boot',):
            self.state = 'Booted'
        if arguments[:1] == ('shutdown',):
            self.state = 'Shutdown'
        return finished()

    def did(self, verb: str) -> bool:
        return any(call[:1] == (verb,) for call in self.calls)


class Run(unittest.TestCase):
    def run_with(self, state: str, command_result=None, command_error=None) -> tuple[FakeSimctl, mock.Mock, int]:
        fake = FakeSimctl(state)
        command = mock.Mock(return_value=finished(command_result or 0), side_effect=command_error)
        with mock.patch.object(sim, 'simctl', fake), mock.patch.object(sim.subprocess, 'run', command):
            try:
                code = sim.run(['true'], None)
            except KeyboardInterrupt:
                code = -1
        return fake, command, code

    def test_a_shut_down_simulator_is_booted_waited_for_and_shut_down_after(self):
        # Arrange / Act
        fake, _, code = self.run_with('Shutdown')
        # Assert
        self.assertEqual(code, 0)
        self.assertEqual([call[0] for call in fake.calls], ['list', 'boot', 'bootstatus', 'shutdown'])
        self.assertEqual(fake.state, 'Shutdown')

    def test_a_simulator_the_owner_has_running_is_left_running(self):
        # Arrange / Act
        fake, _, _ = self.run_with('Booted')
        # Assert
        self.assertFalse(fake.did('boot'))
        self.assertFalse(fake.did('shutdown'))
        self.assertEqual(fake.state, 'Booted')

    def test_the_command_gets_the_variable_and_its_status_is_the_runs(self):
        # Arrange / Act
        _, command, code = self.run_with('Booted', command_result=3)
        # Assert
        self.assertEqual(code, 3)
        self.assertEqual(command.call_args.kwargs['env'][sim.VARIABLE], UDID)

    def test_a_failing_command_still_shuts_down_what_it_booted(self):
        # Arrange / Act
        fake, _, _ = self.run_with('Shutdown', command_error=OSError('no such command'))
        # Assert
        self.assertEqual(fake.state, 'Shutdown')

    def test_ctrl_c_still_shuts_down_what_it_booted(self):
        # Arrange / Act
        fake, _, _ = self.run_with('Shutdown', command_error=KeyboardInterrupt())
        # Assert
        self.assertEqual(fake.state, 'Shutdown')


PROBE_SOURCE = r'''
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(int argc, char **argv) {
    const char *mode = getenv("GE_PROBE");
    if (mode == NULL) return 2;
    if (strcmp(mode, "exit5") == 0) return 5;
    if (strcmp(mode, "segv") == 0) { raise(SIGSEGV); return 0; }
    if (strcmp(mode, "sleep") == 0) { sleep(120); return 0; }
    if (strcmp(mode, "print") == 0) {
        const char *path = getenv("GE_PROBE_PATH");
        FILE *file = path ? fopen(path, "r") : NULL;
        printf("path %s %s\n", path ? path : "-", file ? "opened" : "missing");
        return 0;
    }
    return 3;
}
'''


def live_reason() -> str | None:
    """Why the live cases cannot run here, or None when they can."""
    if platform.system() != 'Darwin' or shutil.which('xcrun') is None:
        return 'not a Mac with Xcode'
    try:
        sim.pick_device(json.loads(sim.simctl('list', '-j', 'devices', 'available', timeout=60).stdout), None)
    except (sim.SimulatorError, OSError, subprocess.SubprocessError, ValueError) as error:
        return f'no tvOS simulator: {error}'
    return None


LIVE_REASON = live_reason()
RUNS_KILLED = 6


@unittest.skipIf(LIVE_REASON is not None, LIVE_REASON or '')
class Live(unittest.TestCase):
    """The measurement's behaviours, through the helper, in the real simulator."""

    @classmethod
    def setUpClass(cls):
        cls.folder = Path(tempfile.mkdtemp(prefix='midas-tvos-sim-'))
        source = cls.folder/'probe.c'
        source.write_text(PROBE_SOURCE)
        cls.probe = cls.folder/'probe'
        subprocess.run(['xcrun', '-sdk', 'appletvsimulator', 'clang', '-target', 'arm64-apple-tvos17.0-simulator',
                        str(source), '-o', str(cls.probe)], check=True, timeout=120)
        cls.mac_probe = cls.folder/'mac-probe'
        subprocess.run(['xcrun', '-sdk', 'macosx', 'clang', str(source), '-o', str(cls.mac_probe)],
                       check=True, timeout=120)
        cls.session = sim.Booted(None)
        cls.udid = cls.session.__enter__()

    @classmethod
    def tearDownClass(cls):
        cls.session.__exit__(None, None, None)
        shutil.rmtree(cls.folder, ignore_errors=True)

    def setUp(self):
        patcher = mock.patch.dict(os.environ, {sim.VARIABLE: self.udid})
        patcher.start()
        self.addCleanup(patcher.stop)

    def spawn(self, mode: str, timeout: float = 60, **extra: str) -> tuple[int | None, str]:
        env = sim.environment(dict(os.environ, GE_PROBE=mode, **extra), cwd=self.folder)
        argv = sim.launch(self.probe)
        try:
            done = subprocess.run(argv, cwd=self.folder, env=env, capture_output=True, text=True, timeout=timeout)
        except subprocess.TimeoutExpired:
            return None, ''
        text = done.stdout + done.stderr
        return sim.status(done.returncode, text), text

    def test_an_exit_status_passes_through(self):
        # Arrange / Act
        code, _ = self.spawn('exit5')
        # Assert
        self.assertEqual(code, 5)

    def test_a_crash_reads_as_its_signal(self):
        # Arrange / Act
        code, text = self.spawn('segv')
        # Assert
        self.assertEqual(code, -11, text)

    def test_a_timed_out_run_leaves_no_process_once_it_is_ended(self):
        # Arrange: a timeout's SIGKILL of simctl leaves the child running about two times in five
        # (measured), so several runs make a leftover all but certain without end().
        codes = []
        # Act
        for _ in range(RUNS_KILLED):
            codes.append(self.spawn('sleep', timeout=2)[0])
            sim.end(self.probe)
        # Assert
        self.assertEqual(codes, [None]*RUNS_KILLED)
        self.assertFalse(probe_running(self.probe))

    def test_a_relative_path_in_the_environment_reaches_the_child_absolute(self):
        # Arrange
        (self.folder/'route.txt').write_text('x')
        # Act
        code, text = self.spawn('print', GE_PROBE_PATH='route.txt')
        # Assert
        self.assertEqual(code, 0, text)
        self.assertIn(f'path {(self.folder/"route.txt").resolve()} opened', text)

    def test_a_macos_executable_is_refused(self):
        # Arrange / Act / Assert
        with self.assertRaisesRegex(sim.SimulatorError, 'MACOS'):
            sim.launch(self.mac_probe)


def probe_running(probe: Path) -> bool:
    return subprocess.run(['pgrep', '-f', str(probe.resolve())], capture_output=True, timeout=10).returncode == 0


if __name__ == '__main__':
    unittest.main()
