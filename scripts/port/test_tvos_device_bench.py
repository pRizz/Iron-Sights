"""device-bench and device-smoke on the owner's Apple TV (TV-004 Task 6, scripts/port/tvos_device_bench.py).

tvos_device's calls are faked: each case checks what a command sends the Apple TV and how it judges
what comes back.
"""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import tvos_device_bench  # noqa: E402

DEVICE = "00008110-0019259021D9A01E"
CHECK = "io.example.app.check"


def bench_log(ticks=range(250, 4000, 1), interval=16000):
    """A ge-bench 1 frame log: a frame a tick in a stage (not the title), each INTERVAL us."""
    rows = [f"{interval},{interval - 2000},1000,0,3000,500,0,90,25,{tick},0,0,0,0,0" for tick in ticks]
    columns = "interval,run,swap,lim,sim,audio,pacer,draws,stage,tick,rooms,models,tex,shaders,uploads"
    return "\n".join(["# ge-bench 1 render_thread=1", columns, *rows]) + "\n"


class FakeDevice:
    """tvos_device's calls, recorded; copy_from writes what the case gives for each file name."""

    def __init__(self, files):
        self.files, self.calls, self.envs = files, [], []

    def launch(self, device, bundle_id, env, console, seconds, before_end=None):
        self.calls.append(("launch", bundle_id))
        self.envs.append(dict(env))
        Path(console).write_text(self.files.get("console", lambda env: "")(env))
        return 0

    def copy_to(self, device, bundle_id, source, destination):
        self.calls.append(("copy_to", bundle_id, destination, Path(source).read_text()))

    def copy_from(self, device, bundle_id, source, destination):
        self.calls.append(("copy_from", bundle_id, source))
        Path(destination).write_text(self.files[Path(source).name](self.envs[-1]))

    def patches(self):
        return [mock.patch.object(tvos_device_bench.tvos_device, name, getattr(self, name))
                for name in ("launch", "copy_to", "copy_from")]


def run_with(fake, action):
    with tempfile.TemporaryDirectory() as folder:
        for patch in fake.patches():
            patch.start()
        try:
            return action(Path(folder))
        finally:
            mock.patch.stopall()


class DeviceBench(unittest.TestCase):
    def test_device_bench_pushes_route_and_fetches_log(self):
        # Arrange
        fake = FakeDevice({"bench.csv": lambda env: bench_log()})
        # Act
        result = run_with(fake, lambda folder: tvos_device_bench.bench(
            DEVICE, CHECK, folder, lowres=1080, repeats=1, scenarios=("dam-walk",), env={}))
        # Assert: the route and midas.ini go into the root before the launch, the log comes back
        pushed = {call[2]: call[3] for call in fake.calls if call[0] == "copy_to"}
        self.assertTrue(pushed[f"{tvos_device_bench.CACHES_ROOT}/route.rec"].startswith("P 1 "))
        self.assertIn("low_res=1080", pushed[f"{tvos_device_bench.CACHES_ROOT}/midas.ini"])
        env = fake.envs[0]
        self.assertEqual((env["GE_BENCH"], env["GE_INPUTPLAY"], env["GE_STAGE"]), ("bench.csv", "route.rec", "dam"))
        self.assertNotIn("GE_ROM", env)
        self.assertIn(("copy_from", CHECK, f"{tvos_device_bench.CACHES_ROOT}/bench.csv"), fake.calls)
        self.assertEqual(result["dam-walk"]["frame_ms_p50"]["median"], 16.0)

    def test_device_bench_adds_its_settings_to_midas_ini(self):
        # Arrange
        fake = FakeDevice({"bench.csv": lambda env: bench_log()})
        # Act
        run_with(fake, lambda folder: tvos_device_bench.bench(
            DEVICE, CHECK, folder, lowres=1080, repeats=1, scenarios=("dam-walk",), env={},
            settings=("hdr_output=1",)))
        # Assert: after the resolution, in the same [display] section
        pushed = {call[2]: call[3] for call in fake.calls if call[0] == "copy_to"}
        self.assertTrue(pushed[f"{tvos_device_bench.CACHES_ROOT}/midas.ini"].endswith("low_res=1080\nhdr_output=1\n"))

    def test_device_bench_starts_with_hdr_output_off(self):
        # Arrange
        fake = FakeDevice({"bench.csv": lambda env: bench_log()})
        # Act
        run_with(fake, lambda folder: tvos_device_bench.bench(
            DEVICE, CHECK, folder, lowres=1080, repeats=1, scenarios=("dam-walk",), env={}))
        # Assert: the game's own default is on, and a run without it is the baseline
        pushed = {call[2]: call[3] for call in fake.calls if call[0] == "copy_to"}
        self.assertTrue(pushed[f"{tvos_device_bench.CACHES_ROOT}/midas.ini"].endswith("low_res=1080\nhdr_output=0\n"))

    def test_device_bench_hides_the_remote(self):
        # Arrange
        fake = FakeDevice({"bench.csv": lambda env: bench_log()})
        # Act
        run_with(fake, lambda folder: tvos_device_bench.bench(
            DEVICE, CHECK, folder, lowres=0, repeats=1, scenarios=("dam-walk",), env={}))
        # Assert
        self.assertEqual(fake.envs[0]["SDL_JOYSTICK_MFI"], "0")

    def test_device_bench_repeats_each_scenario(self):
        # Arrange
        fake = FakeDevice({"bench.csv": lambda env: bench_log()})
        # Act
        result = run_with(fake, lambda folder: tvos_device_bench.bench(
            DEVICE, CHECK, folder, lowres=0, repeats=3, scenarios=("dam-walk", "temple-4p"), env={}))
        # Assert
        self.assertEqual(len(fake.envs), 6)
        self.assertEqual(result["temple-4p"]["runs"], 3)
        self.assertEqual(fake.envs[3]["GE_MP"], "temple")


def mission_console(frames):
    def console(env):
        return (f"ge: GE_STAGE direct launch: {env['GE_STAGE']}\n"
                f"ge: frame limit reached: frames={frames}\nThe app terminated with the exit code 0.\n")
    return console


class DeviceSmoke(unittest.TestCase):
    def smoke(self, console, log=lambda env: "ge: store: restored 0, pushed 0, 0 bytes\n", settings=()):
        self.fake = FakeDevice({"console": console, "dam.log": log})
        self.fake.files.update({f"{stage}.log": log for stage in tvos_device_bench.MISSIONS})
        return run_with(self.fake, lambda folder: tvos_device_bench.smoke(
            DEVICE, CHECK, folder, env={}, settings=settings))

    def test_device_smoke_runs_each_mission(self):
        # Act
        results = self.smoke(mission_console(tvos_device_bench.MISSION_FRAMES))
        # Assert: 20 launches, each a mission with the smoke's variables, each judged a pass
        self.assertEqual([env["GE_STAGE"] for env in self.fake.envs], list(tvos_device_bench.MISSIONS))
        env = self.fake.envs[0]
        self.assertEqual((env["GE_FRAMES"], env["GE_SEED"], env["GE_CHEATS"], env["GE_STAGE_AFTER"]),
                         ("10000", "1", "invuln,invis", "1"))
        self.assertEqual(env["GE_TVOS_LOG"], "dam.log")
        self.assertEqual(len(results), 20)
        self.assertTrue(all(passed for _, passed, _ in results))

    def test_device_smoke_pushes_its_settings_once(self):
        # Act
        self.smoke(mission_console(tvos_device_bench.MISSION_FRAMES), settings=("hdr_output=1",))
        # Assert
        pushed = [call[3] for call in self.fake.calls if call[0] == "copy_to"]
        self.assertEqual(pushed, ["[display]\nhdr_output=1\n"])

    def test_device_smoke_pushes_no_settings_file_unasked(self):
        # Act
        self.smoke(mission_console(tvos_device_bench.MISSION_FRAMES))
        # Assert
        self.assertEqual([call for call in self.fake.calls if call[0] == "copy_to"], [])

    def test_device_smoke_fails_a_run_the_icon_stage_took(self):
        # Act
        results = self.smoke(mission_console(tvos_device_bench.MISSION_FRAMES),
                             log=lambda env: "ge: icons: preparing in process before the title\n")
        # Assert
        self.assertEqual(results[0][1:], (False, "icon stage took the run"))

    def test_device_smoke_fails_a_mission_short_of_its_frames(self):
        # Act
        results = self.smoke(mission_console(600))
        # Assert
        self.assertFalse(results[0][1])

    def test_device_smoke_reads_the_exit_status(self):
        # Act / Assert
        self.assertEqual(tvos_device_bench.exit_status("The app terminated with the exit code 3.\n"), 3)
        self.assertIsNone(tvos_device_bench.exit_status("Waiting for the application to terminate…\n"))


if __name__ == "__main__":
    unittest.main()
