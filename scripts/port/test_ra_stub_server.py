"""ROM-free tests for what ra_stub_server.py and ra_coverage.py give a run of
the game (FORK-136, RA-MAC): a Mac's run is hidden, out of the Dock and kept
to its own folder, the login file is its owner's alone, and each host has its
own place for the report. No game or server is started."""
import importlib.util
import os
from pathlib import Path
import shutil
import tempfile
import unittest

HERE = Path(__file__).resolve().parent


def load(name):
    spec = importlib.util.spec_from_file_location(name, HERE/f'{name}.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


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
