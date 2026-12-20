"""Frame time and the mission smoke on the owner's Apple TV (TV-004 Task 6, scripts/port/apple_tv_tv_004.md).

`tvos_build.py device-bench` and `device-smoke` install the check app once and call `bench` or
`smoke` here; the check app is uninstalled after them, after a failure too (tvos_build.check_app).

`bench` runs each scenario of bench/scenarios.json it is given (the smoke's three by default) REPEATS
times, as bench.py runs it on a computer: unpaced at a fixed tick, replaying the scenario's
generated route, with bench.py's midas.ini plus `low_res` (0 is the screen's own 3840 x 2160, 1080
the 3D drawn at 1080 lines and scaled up). The route and midas.ini are pushed into the game's root,
and the frame log (GE_BENCH) fetched back and read by bench_metrics. The ROM is the bundle's and
the screen the television's, so GE_ROM and GE_WINDOW are left out.

`smoke` plays the 20 missions one after another (audit_buffers.MISSIONS), each MISSION_FRAMES
frames with the simulator smoke's variables, each with a log of its own, and judges each by
audit_buffers.mission_verdict, the simulator smoke's rule.
"""
from pathlib import Path
import re
import sys
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "bench"))
import audit_buffers  # noqa: E402
import bench_metrics  # noqa: E402
import bench_plan  # noqa: E402
import tvos_device  # noqa: E402
import tvos_sim  # noqa: E402

CACHES_ROOT = tvos_device.CACHES_ROOT
SCENARIOS = HERE / "bench/scenarios.json"
SMOKE_SCENARIOS = ("cradle-fight", "dam-walk", "temple-4p")
# A run ends itself at its end tick (GE_BENCH_END) or its frame limit; these bound one that does not.
BENCH_SECONDS = 600
MISSIONS = audit_buffers.MISSIONS
MISSION_FRAMES = 10000
MISSION_SECONDS = 600
SMOKE_CHEATS = "invuln,invis"
NOT_ON_DEVICE = ("GE_ROM", "GE_WINDOW")
EXIT = re.compile(r"terminated with the exit code (-?\d+)")


def exit_status(console: str):
    """The app's exit status as devicectl's CONSOLE reports it, or None when it never ended."""
    found = EXIT.findall(console)
    return int(found[-1]) if found else None


def push_text(device: str, bundle_id: str, folder: Path, name: str, text: str) -> None:
    """Write TEXT to FOLDER/NAME and copy it into the game's root as NAME."""
    path = folder / name
    path.write_text(text, encoding="utf-8", newline="\n")
    tvos_device.copy_to(device, bundle_id, path, f"{CACHES_ROOT}/{name}")


def bench_run(device: str, bundle_id: str, folder: Path, scenario: dict, lowres: int, env: dict,
              settings=()) -> dict:
    """One measured run of SCENARIO at LOWRES, with SETTINGS ([display] lines such as hdr_output=1)
    after it in midas.ini; bench_metrics.run_metrics of its frame log. HDR Output, on by default in
    the game (FORK-082), is off unless SETTINGS says: the baseline does not wait on the television."""
    baseline = [] if any(line.startswith("hdr_output=") for line in settings) else ["hdr_output=0"]
    push_text(device, bundle_id, folder, "route.rec", bench_plan.route_text(scenario))
    push_text(device, bundle_id, folder, "midas.ini",
              bench_plan.ini_text([f"low_res={lowres}", *baseline, *settings]))
    push_text(device, bundle_id, folder, "bench.csv", "")   # a run that writes none fails to parse
    run = bench_plan.run_env(scenario, "", "", "bench.csv", "route.rec")
    for name in NOT_ON_DEVICE:
        run.pop(name)
    child = {**tvos_sim.CHILD_DEFAULTS, **env, **run}   # the Remote hidden: the route is player 1
    tvos_device.launch(device, bundle_id, child, folder / "bench-console.log", BENCH_SECONDS)
    tvos_device.copy_from(device, bundle_id, f"{CACHES_ROOT}/bench.csv", folder / "bench.csv")
    text = (folder / "bench.csv").read_text(encoding="utf-8")
    return bench_metrics.run_metrics(text, scenario["warmup_ticks"], bench_plan.end_tick(scenario))


def frame_line(metrics: dict, value=lambda number: number) -> str:
    return (f"median {value(metrics['frame_ms_p50']):.2f} ms, 99th percentile "
            f"{value(metrics['frame_ms_p99']):.2f} ms, {value(metrics['over_16ms']):g} frames over 16.7 ms")


def bench(device: str, bundle_id: str, folder: Path, lowres: int, repeats: int = 3,
          scenarios=SMOKE_SCENARIOS, env=None, settings=()) -> dict:
    """Each of SCENARIOS REPEATS times at LOWRES with SETTINGS (bench_run); bench_metrics.summarize
    of each one's runs."""
    config = bench_plan.load_config(SCENARIOS.read_text(encoding="utf-8"))
    summaries = {}
    for name in scenarios:
        runs = []
        for repeat in range(repeats):
            runs.append(bench_run(device, bundle_id, folder, config["scenarios"][name], lowres, env or {},
                                  settings))
            print(f"{name} low_res={lowres} run {repeat + 1}: {frame_line(runs[-1])}", flush=True)
        summaries[name] = bench_metrics.summarize(runs)
        print(f"{name} low_res={lowres}, the median of {repeats}: "
              f"{frame_line(summaries[name], lambda number: number['median'])}", flush=True)
    return summaries


def smoke(device: str, bundle_id: str, folder: Path, env: dict, missions=MISSIONS,
          frames: int = MISSION_FRAMES, settings=()) -> list:
    """Each of MISSIONS for FRAMES frames, with SETTINGS ([display] lines such as hdr_output=1) as
    the game's midas.ini when there are any; a (stage, passed, reason) for each."""
    results, started = [], time.monotonic()
    if settings:   # the missions run with GE_NOINISAVE, so the file stays as pushed
        push_text(device, bundle_id, folder, "midas.ini", "\n".join(("[display]", *settings)) + "\n")
    for stage in missions:
        log, console = f"{stage}.log", folder / f"{stage}.console.log"
        child = {**tvos_sim.CHILD_DEFAULTS, **env, "GE_TVOS_LOG": log, "GE_STAGE": stage, "GE_STAGE_AFTER": "1",
                 "GE_FRAMES": str(frames), "GE_SEED": "1", "GE_CHEATS": SMOKE_CHEATS, "GE_NOINISAVE": "1"}
        tvos_device.launch(device, bundle_id, child, console, MISSION_SECONDS)
        tvos_device.copy_from(device, bundle_id, f"Library/Caches/{log}", folder / log)
        text = console.read_text(encoding="utf-8", errors="replace") + (folder / log).read_text(
            encoding="utf-8", errors="replace")
        status = exit_status(text)
        passed, reason = audit_buffers.mission_verdict(status, text, frames, MISSION_SECONDS)
        print(f"{stage}: PASS" if passed else f"{stage}: FAIL ({reason})", flush=True)
        results.append((stage, passed, reason))
    print(f"device smoke: {sum(passed for _, passed, _ in results)} of {len(results)} PASS in "
          f"{time.monotonic() - started:.0f} s", flush=True)
    return results
