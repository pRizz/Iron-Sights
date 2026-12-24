"""ROM-free tests for what ra_stub_server.py and ra_coverage.py give a run of
the game (FORK-136, RA-MAC): a Mac's run is hidden, out of the Dock and kept
to its own folder, the login file is its owner's alone, and each host has its
own place for the report; and (RA-TV) under tvos_sim.py the game is started
in the tvOS simulator and must name tvOS. No game or server is started: a
shell script stands in for the game where one is run."""
import importlib.util
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent


def load(name):
    spec = importlib.util.spec_from_file_location(name, HERE/f'{name}.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


sys.path.insert(0, str(HERE))
import tvos_sim  # noqa: E402
import tvos_sim_testkit  # noqa: E402

stub = load('ra_stub_server')
coverage = load('ra_coverage')


class FolderCase(unittest.TestCase):
    def setUp(self):
        self.folder = Path(tempfile.mkdtemp(prefix='midas-ra-tools-'))
        self.addCleanup(shutil.rmtree, self.folder, ignore_errors=True)


class RunEnvironmentTests(FolderCase):
    def test_a_hidden_mac_run_is_hidden_out_of_the_dock_and_kept_to_its_folder(self):
        # Act
        env = stub.run_environment(self.folder, False, 'darwin')
        # Assert
        self.assertEqual(env, {'GE_WINDOW_HIDDEN': '1', 'SDL_MAC_BACKGROUND_APP': '1', 'SDL_VIDEODRIVER': 'cocoa',
                               'HOME': str(self.folder/'home'), 'GE_ICON_CACHE_DIR': str(self.folder/'icons')})

    def test_a_mac_run_makes_its_home_and_icon_folders(self):
        # Act
        stub.run_environment(self.folder, False, 'darwin')
        # Assert
        self.assertTrue((self.folder/'home').is_dir() and (self.folder/'icons').is_dir())

    def test_a_later_mac_run_in_the_same_folder_keeps_the_first_ones_folders(self):
        # Arrange
        stub.run_environment(self.folder, False, 'darwin')
        (self.folder/'home'/'kept').write_text('x')
        # Act
        stub.run_environment(self.folder, False, 'darwin')
        # Assert
        self.assertTrue((self.folder/'home'/'kept').is_file())

    def test_a_visible_mac_run_shows_its_window_and_is_still_kept_to_its_folder(self):
        # Act
        env = stub.run_environment(self.folder, True, 'darwin')
        # Assert
        self.assertEqual(env, {'SDL_VIDEODRIVER': 'cocoa', 'HOME': str(self.folder/'home'),
                               'GE_ICON_CACHE_DIR': str(self.folder/'icons')})

    def test_a_hidden_linux_run_only_hides_its_window(self):
        self.assertEqual(stub.run_environment(self.folder, False, 'linux'), {'GE_WINDOW_HIDDEN': '1'})

    def test_a_hidden_windows_run_only_hides_its_window(self):
        self.assertEqual(stub.run_environment(self.folder, False, 'win32'), {'GE_WINDOW_HIDDEN': '1'})

    def test_a_visible_windows_run_adds_nothing(self):
        self.assertEqual(stub.run_environment(self.folder, True, 'win32'), {})

    def test_a_run_off_the_mac_makes_no_folder(self):
        # Act
        stub.run_environment(self.folder, False, 'linux')
        # Assert
        self.assertEqual(list(self.folder.iterdir()), [])


class LaunchEnvironmentTests(FolderCase):
    def test_an_inherited_data_root_is_dropped_on_a_mac(self):
        # Arrange (an absolute GE_DATA_ROOT takes the game's root from the run folder: main.c)
        inherited = {'GE_DATA_ROOT': '/somewhere/real', 'GE_ROM': '/a/rom'}
        # Act
        env = stub.launch_environment(inherited, self.folder, False, 'darwin')
        # Assert
        self.assertNotIn('GE_DATA_ROOT', env)

    def test_an_inherited_data_root_is_dropped_on_linux(self):
        # Act
        env = stub.launch_environment({'GE_DATA_ROOT': '/somewhere/real'}, self.folder, False, 'linux')
        # Assert
        self.assertEqual(env, {'GE_WINDOW_HIDDEN': '1'})

    def test_what_a_mac_run_sets_wins_over_what_it_was_given(self):
        # Arrange
        given = {'HOME': '/Users/someone', 'GE_ICON_CACHE_DIR': '/Users/someone/cache', 'SDL_MAC_BACKGROUND_APP': '0'}
        # Act
        env = stub.launch_environment(given, self.folder, False, 'darwin')
        # Assert
        self.assertEqual((env['HOME'], env['GE_ICON_CACHE_DIR'], env['SDL_MAC_BACKGROUND_APP']),
                         (str(self.folder/'home'), str(self.folder/'icons'), '1'))

    def test_the_rest_of_what_it_was_given_is_kept(self):
        # Act
        env = stub.launch_environment({'GE_ROM': '/a/rom', 'GE_SHOT': '120'}, self.folder, True, 'win32')
        # Assert
        self.assertEqual(env, {'GE_ROM': '/a/rom', 'GE_SHOT': '120'})

    def test_the_environment_it_was_given_is_not_changed(self):
        # Arrange
        given = {'GE_DATA_ROOT': '/somewhere/real'}
        # Act
        stub.launch_environment(given, self.folder, False, 'darwin')
        # Assert
        self.assertEqual(given, {'GE_DATA_ROOT': '/somewhere/real'})


    def test_a_mac_refuses_from_env_every_name_its_runs_set(self):
        # Arrange
        asked = dict.fromkeys(stub.run_environment(self.folder, False, 'darwin'), 'x')
        # Act / Assert
        self.assertEqual(stub.refused_env(asked, 'darwin'), sorted(asked))


class RefusedEnvTests(unittest.TestCase):
    def test_every_host_refuses_a_data_root(self):
        for platform in ('darwin', 'linux', 'win32'):
            self.assertEqual(stub.refused_env({'GE_DATA_ROOT': '/x', 'GE_SHOT': '1'}, platform), ['GE_DATA_ROOT'])


    def test_a_mac_refuses_the_variables_that_hide_and_place_a_run(self):
        # Arrange
        asked = {'GE_SHOT': '120', 'HOME': '/elsewhere', 'GE_WINDOW_HIDDEN': '0'}
        # Act / Assert
        self.assertEqual(stub.refused_env(asked, 'darwin'), ['GE_WINDOW_HIDDEN', 'HOME'])

    def test_other_hosts_refuse_none(self):
        self.assertEqual(stub.refused_env({'HOME': '/elsewhere'}, 'win32'), [])


@unittest.skipUnless(os.name == 'posix', 'file modes are POSIX ones')
class LoginPrivateTests(FolderCase):
    def stored(self, folder_mode, file_mode):
        """A login file in the run folder with these modes."""
        login = self.folder/'Data'/'RetroAchievements'/'login.ini'
        login.parent.mkdir(parents=True)
        login.write_text('username=someone\ntoken=abc\n')
        login.parent.chmod(folder_mode)
        login.chmod(file_mode)

    def test_a_login_only_its_owner_can_read_has_no_problem(self):
        # Arrange
        self.stored(0o700, 0o600)
        # Act / Assert
        self.assertEqual(stub.login_private(self.folder, 'darwin'), [])

    def test_a_login_file_others_can_read_is_a_problem(self):
        # Arrange
        self.stored(0o700, 0o644)
        # Act
        found = stub.login_private(self.folder, 'linux')
        # Assert
        self.assertEqual(found, ['the login file can be read by others (mode 644, not 600)'])

    def test_a_login_folder_others_can_list_is_a_problem(self):
        # Arrange
        self.stored(0o755, 0o600)
        # Act
        found = stub.login_private(self.folder, 'darwin')
        # Assert
        self.assertEqual(found, ["the login file's folder can be listed by others (mode 755, not 700)"])

    def test_windows_has_no_such_modes_to_check(self):
        # Arrange
        self.stored(0o755, 0o644)
        # Act / Assert
        self.assertEqual(stub.login_private(self.folder, 'win32'), [])

    def test_a_run_that_stored_no_login_has_nothing_to_check(self):
        self.assertEqual(stub.login_private(self.folder, 'darwin'), [])


class UserAgentTests(unittest.TestCase):
    def test_a_macs_user_agent_is_well_formed(self):
        self.assertTrue(stub.AGENT.match('IronSights/1169-g3463c687b (macOS) rcheevos/12.5'))

    def test_a_windows_user_agent_is_well_formed(self):
        self.assertTrue(stub.AGENT.match('IronSights/1164-gb2b98af9c (Windows) rcheevos/12.5'))

    def test_a_linux_user_agent_is_well_formed(self):
        self.assertTrue(stub.AGENT.match('IronSights/1164 (Linux) rcheevos/12.5'))

    def test_an_apple_tv_agent_is_well_formed(self):
        self.assertTrue(stub.AGENT.match('IronSights/1169-g90b1ba932 (tvOS) rcheevos/12.5'))

    def test_a_system_the_client_is_not_built_for_is_not_well_formed(self):
        self.assertIsNone(stub.AGENT.match('IronSights/1169 (iOS) rcheevos/12.5'))


# What a stand-in for the game prints: the variables a run is given, and where it started.
STAND_IN = """#!/bin/sh
echo "host=$GE_RA_TEST_HOST rom=$GE_ROM"
echo "driver=${SDL_VIDEODRIVER-unset} hidden=${GE_WINDOW_HIDDEN-unset} dock=${SDL_MAC_BACKGROUND_APP-unset}"
echo "password=${MIDAS_RA_TEST_PASSWORD-unset}"
"""


@unittest.skipUnless(os.name == 'posix', 'the stand-in game is a shell script')
class RunGameTests(FolderCase):
    def setUp(self):
        super().setUp()
        self.exe = self.folder/'build'/'IronSights'
        self.exe.parent.mkdir()
        self.exe.write_text(STAND_IN)
        self.exe.chmod(0o755)
        self.run_folder = self.folder/'run'
        self.run_folder.mkdir()

    def run_game(self, how='token'):
        return stub.run_game(self.exe, Path('/no/such/rom.z64'), self.run_folder, 'http://127.0.0.1:9', 5.0, False,
                             how, lambda log: 'password=' in log)

    def test_a_host_run_starts_the_game_itself(self):
        # Arrange / Act
        with mock.patch.dict(os.environ, {tvos_sim.VARIABLE: ''}):
            log = self.run_game()
        # Assert
        self.assertIn('host=http://127.0.0.1:9 rom=/no/such/rom.z64', log)
        self.assertIn('hidden=1', log)

    def test_a_simulator_run_starts_the_game_through_simctl(self):
        # Arrange
        with tvos_sim_testkit.FakeSimulator() as simulator, mock.patch.object(tvos_sim, 'end'):
            # Act
            log = self.run_game()
            spawns = simulator.spawns()
        # Assert
        self.assertEqual(len(spawns), 1)
        self.assertEqual(spawns[0]['argv'][:3], ['simctl', 'spawn', tvos_sim_testkit.UDID])
        self.assertEqual(Path(spawns[0]['argv'][3]), (self.run_folder/'IronSights').resolve())
        self.assertIn('host=http://127.0.0.1:9 rom=/no/such/rom.z64', log)

    def test_a_simulator_run_is_given_none_of_the_macs_window_variables(self):
        # Arrange / Act (the simulator has UIKit alone: tvos_sim leaves the host's display out)
        with tvos_sim_testkit.FakeSimulator(), mock.patch.object(tvos_sim, 'end'):
            log = self.run_game()
        # Assert
        self.assertIn('driver=unset hidden=unset dock=unset', log)

    def test_a_simulator_run_is_given_the_rom_the_host_named(self):
        # Arrange (tvos_sim passes on what a harness changed; a GE_ROM the host already had is unchanged)
        with tvos_sim_testkit.FakeSimulator(), mock.patch.object(tvos_sim, 'end'), \
                mock.patch.dict(os.environ, {'GE_ROM': '/no/such/rom.z64'}):
            # Act
            log = self.run_game()
        # Assert
        self.assertIn('rom=/no/such/rom.z64', log)

    def test_a_simulator_run_is_given_the_password_to_type(self):
        # Arrange / Act
        with tvos_sim_testkit.FakeSimulator(), mock.patch.object(tvos_sim, 'end'):
            log = self.run_game('password')
        # Assert
        self.assertIn(f'password={stub.PASSWORD}', log)

    def test_a_simulator_run_ends_the_game_it_left(self):
        # Arrange (simctl's child can outlive a killed simctl: tvos_sim.end is what ends it)
        with tvos_sim_testkit.FakeSimulator(), mock.patch.object(tvos_sim, 'end') as end:
            # Act
            self.run_game()
        # Assert
        end.assert_called_once_with(self.run_folder/'IronSights')

    def test_a_simulator_run_that_fails_to_start_still_ends_the_game(self):
        # Arrange
        with tvos_sim_testkit.FakeSimulator(), mock.patch.object(tvos_sim, 'end') as end, \
                mock.patch.object(stub.subprocess, 'Popen', side_effect=OSError('no simctl')):
            # Act
            with self.assertRaises(OSError):
                self.run_game()
        # Assert
        end.assert_called_once_with(self.run_folder/'IronSights')


class RunEndTests(unittest.TestCase):
    def test_a_login_run_is_not_over_until_its_badges_are_ready(self):
        # The simulator draws about a frame a second, so the awards can come before the badges do.
        self.assertFalse(stub.badges_settled('ge: ra: badges: 5 to make ready\n'))
        self.assertTrue(stub.badges_settled('ge: ra: badges: 5 to make ready\nge: ra: badges: 3 of 5 ready\n'))

    def test_a_paused_run_on_a_host_waits_five_seconds_for_an_unlock(self):
        with mock.patch.dict(os.environ, {tvos_sim.VARIABLE: ''}):
            self.assertEqual(stub.pause_wait(), 5.0)

    def test_a_paused_run_in_the_simulator_waits_longer(self):
        # Five seconds there are five frames: too few to say that no unlock was coming.
        with tvos_sim_testkit.FakeSimulator():
            self.assertEqual(stub.pause_wait(), 30.0)


class AgentProblemTests(unittest.TestCase):
    MAC = 'IronSights/1169-g3463c687b (macOS) rcheevos/12.5'
    TV = 'IronSights/1169-g3463c687b (tvOS) rcheevos/12.5'

    def test_one_well_formed_agent_is_no_problem(self):
        self.assertEqual(stub.agent_problems([self.MAC], simulated=False), [])

    def test_two_agents_are_a_problem(self):
        self.assertTrue(stub.agent_problems([self.MAC, self.TV], simulated=False))

    def test_a_malformed_agent_is_a_problem(self):
        self.assertTrue(stub.agent_problems(['IronSights'], simulated=False))

    def test_a_simulator_run_that_names_tvos_is_no_problem(self):
        self.assertEqual(stub.agent_problems([self.TV], simulated=True), [])

    def test_a_simulator_run_that_names_a_mac_is_a_problem(self):
        # An Apple TV build has __APPLE__ too, which alone would say macOS.
        found = stub.agent_problems([self.MAC], simulated=True)
        self.assertEqual(len(found), 1)
        self.assertIn('tvOS', found[0])


class CoverageDefaultTests(unittest.TestCase):
    def test_a_mac_keeps_its_report_under_build_mac(self):
        self.assertEqual(coverage.default_out('darwin'), coverage.REPO/'build'/'mac'/'ra-study')

    def test_other_hosts_keep_their_report_under_build_win(self):
        self.assertEqual(coverage.default_out('win32'), coverage.REPO/'build_win'/'ra-study')

    def test_a_mac_has_no_default_login_to_copy(self):
        self.assertIsNone(coverage.default_login('darwin'))

    def test_other_hosts_copy_the_login_of_the_main_checkouts_game(self):
        self.assertEqual(coverage.default_login('win32'), coverage.main_build()/coverage.LOGIN)


if __name__ == '__main__':
    unittest.main()
