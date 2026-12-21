"""Tests for tvos_update.py, the Apple TV's daily update (FORK-123, "The daily update")."""
import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent


def load(name):
    """The module NAME beside this file."""
    spec = importlib.util.spec_from_file_location(name, HERE / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


tvos_update = load("tvos_update")
tvos_device = tvos_update.tvos_device
DEVICE = "00008110-0019259021D9A01E"
OLD, TIP = "a" * 40, "b" * 40
GAME = "file:///private/var/containers/Bundle/Application/C899/IronSights.app/IronSights"


class World:
    """A checkout, a ROM, the remote's tip and an Apple TV, with every step that would leave this
    process recorded in `steps` instead of run."""

    def __init__(self, folder, recorded=None, on_tv=True, awake=False, game_open=False, answers=True,
                 failing=None):
        self.checkout = Path(folder) / "checkout"
        self.checkout.mkdir()
        self.rom = Path(folder) / "rom.z64"
        self.rom.write_text("rom")
        self.on_tv, self.awake, self.game_open, self.answers = on_tv, awake, game_open, answers
        self.failing, self.steps, self.changes = failing, [], ""
        if recorded is not None:
            tvos_update.write_record(self.checkout, recorded, DEVICE)

    def ask(self, answer):
        if not self.answers:
            raise tvos_device.DeviceError("devicectl device info: no answer in 120 s")
        return answer

    def git(self, folder, *arguments, **kwargs):
        if arguments[0] == "status":
            return self.changes
        self.steps.append(arguments[0])
        return ""

    def run_step(self, checkout, step, log):
        if step[0] == self.failing:
            raise tvos_update.Failure(f"{step[0]} failed (1)")
        self.steps.append(step[0])

    def update(self):
        with mock.patch.object(tvos_update, "remote_tip", lambda folder: TIP), \
             mock.patch.object(tvos_update, "git", self.git), \
             mock.patch.object(tvos_update, "run_step", self.run_step), \
             mock.patch.object(tvos_device, "installed",
                               lambda device: self.ask({tvos_update.OWNER_ID} if self.on_tv else set())), \
             mock.patch.object(tvos_device, "screen_on", lambda device: self.ask(self.awake)), \
             mock.patch.object(tvos_device, "running",
                               lambda device: self.ask([GAME] if self.game_open else [])):
            return tvos_update.update(self.rom, DEVICE, self.checkout)


INSTALLED = ["fetch", "checkout", "sdl", "configure", "build", "app", "install"]


class Update(unittest.TestCase):
    def test_does_nothing_when_the_tip_is_installed(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=TIP)
            # Act
            done = world.update()
        # Assert
        self.assertEqual((done.startswith("up to date"), world.steps), (True, []))

    def test_builds_and_installs_a_new_tip(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD)
            # Act
            done = world.update()
            record = tvos_update.read_record(world.checkout)
        # Assert
        self.assertEqual((done.startswith("installed"), world.steps, record["commit"]), (True, INSTALLED, TIP))

    def test_installs_with_no_record(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder)
            # Act
            world.update()
        # Assert
        self.assertEqual(world.steps, INSTALLED)

    def test_installs_again_when_the_app_is_gone_from_the_apple_tv(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=TIP, on_tv=False)
            # Act
            world.update()
        # Assert
        self.assertEqual(world.steps, INSTALLED)

    def test_skips_a_game_open_on_an_awake_apple_tv(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD, awake=True, game_open=True)
            # Act
            with self.assertRaises(tvos_update.Skip):
                world.update()
        # Assert
        self.assertEqual(world.steps, [])

    def test_installs_over_a_game_left_open_on_a_sleeping_apple_tv(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD, awake=False, game_open=True)
            # Act
            world.update()
        # Assert
        self.assertEqual(world.steps, INSTALLED)

    def test_installs_on_an_awake_apple_tv_without_the_game_open(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD, awake=True, game_open=False)
            # Act
            world.update()
        # Assert
        self.assertEqual(world.steps, INSTALLED)

    def test_skips_before_building_when_the_apple_tv_is_silent(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD, answers=False)
            # Act
            with self.assertRaises(tvos_update.Skip):
                world.update()
        # Assert
        self.assertEqual(world.steps, [])

    def test_skips_when_current_by_the_record_and_the_apple_tv_is_silent(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=TIP, answers=False)
            # Act
            with self.assertRaises(tvos_update.Skip) as skip:
                world.update()
        # Assert
        self.assertIn("up to date by the record", str(skip.exception))

    def test_refuses_a_checkout_with_local_changes(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD)
            world.changes = " M src/game/front.c\n"
            # Act
            with self.assertRaises(tvos_update.Failure):
                world.update()
        # Assert
        self.assertEqual(world.steps, [])

    def test_a_failed_build_leaves_the_record_as_it_was(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder, recorded=OLD, failing="build")
            # Act
            with self.assertRaises(tvos_update.Failure):
                world.update()
            record = tvos_update.read_record(world.checkout)
        # Assert
        self.assertEqual((record["commit"], "install" in world.steps), (OLD, False))

    def test_makes_the_checkout_as_a_worktree_when_it_is_missing(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            world = World(folder)
            world.checkout.rmdir()
            # Act
            with mock.patch.object(tvos_update, "git", world.git):
                tvos_update.sync(Path(folder), world.checkout, TIP)
        # Assert
        self.assertEqual(world.steps, ["fetch", "worktree"])


class Steps(unittest.TestCase):
    def test_a_failing_step_reports_the_log_end(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            log = Path(folder) / "last-build.log"
            step = ("build", ["sh", "-c", "echo ninja: build stopped; exit 3"])
            # Act
            with self.assertRaises(tvos_update.Failure) as failure:
                tvos_update.run_step(Path(folder), step, log)
        # Assert
        self.assertIn("build failed (3)", str(failure.exception))
        self.assertIn("ninja: build stopped", str(failure.exception))

    def test_a_silent_remote_is_a_skip(self):
        # Arrange
        def refuse(folder, *arguments, **kwargs):
            raise subprocess.CalledProcessError(128, "git", stderr="fatal: Could not resolve host: github.com\n")
        # Act
        with mock.patch.object(tvos_update, "git", refuse), mock.patch.object(tvos_update.time, "sleep"), \
             self.assertRaises(tvos_update.Skip) as skip:
            tvos_update.remote_tip(Path("."))
        # Assert
        self.assertIn("Could not resolve host", str(skip.exception))


class Schedule(unittest.TestCase):
    def test_the_agent_runs_the_checkout_copy_daily_at_the_time(self):
        # Arrange
        checkout = Path("/repos/Iron-Sights-tv-update")
        # Act
        agent = tvos_update.agent(Path("/roms/ge.z64"), DEVICE, checkout, (4, 0), "/opt/bin:/usr/bin", "/opt/bin/python3")
        # Assert
        self.assertEqual(agent["StartCalendarInterval"], {"Hour": 4, "Minute": 0})
        self.assertEqual(agent["ProgramArguments"],
                         ["/usr/bin/caffeinate", "-i", "/opt/bin/python3", str(checkout / tvos_update.SCRIPT), "run",
                          "--rom", "/roms/ge.z64", "--device", DEVICE, "--checkout", str(checkout)])

    def test_the_job_path_holds_each_tool_once(self):
        # Arrange
        where = {"python3": "/opt/homebrew/bin/python3", "git": "/usr/bin/git", "cmake": "/apps/cmake/bin/cmake",
                 "ninja": "/opt/homebrew/bin/ninja", "xcrun": "/usr/bin/xcrun"}
        # Act
        path = tvos_update.job_path(where.get)
        # Assert
        self.assertEqual(path, "/opt/homebrew/bin:/usr/bin:/apps/cmake/bin:/bin:/usr/sbin:/sbin")

    def test_a_missing_tool_stops_the_schedule(self):
        # Act and assert
        with self.assertRaises(tvos_update.Failure):
            tvos_update.job_path(lambda tool: None)

    def test_a_time_parses(self):
        self.assertEqual(tvos_update.parse_time("04:30"), (4, 30))

    def test_a_bad_time_is_refused(self):
        with self.assertRaises(tvos_update.argparse.ArgumentTypeError):
            tvos_update.parse_time("24:00")


if __name__ == "__main__":
    unittest.main()
