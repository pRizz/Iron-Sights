"""What was on the screen while the update probe ran (UPD-007 Task 1). The system's log does not say
whether macOS showed a question, so a small helper (macos/update_probe_windows.c) lists the windows
again and again: whose each is and on which layer, never a title.

The listing names the player's applications. A row, which is copied to a tracked file, names only the
probe and the system's own processes; the rest is for the terminal.
"""
from collections import Counter
import contextlib
from pathlib import Path
import subprocess
import sys
import time
from typing import Iterator, NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import update_probe_core as core  # noqa: E402
from update_probe_reading import Row  # noqa: E402

SOURCE = Path(__file__).resolve().parent / "macos/update_probe_windows.c"
FOLDER = "screen"
SAMPLE_MS = 50
# Longer than the probe itself is given, so that the runner's own deadline comes first.
WATCH_SECONDS = core.RUN_SECONDS + 30
READY_SECONDS = 10
# What these gain is reported and is no failure: an icon in the Dock may well be a window of theirs.
EXPECTED = {"the probe": (core.NAME, core.EXECUTABLE), "the Dock": ("Dock",),
            "the Window Server": ("Window Server", "WindowServer")}
# The owners a row may name.
SYSTEM = {"tccd", "UserNotificationCenter", "CoreServicesUIAgent", "SecurityAgent", "universalAccessAuthWarn",
          "Notification Center", "System Settings", "loginwindow"}


class Window(NamedTuple):
    owner: str
    layer: int


class Sample(NamedTuple):
    """The windows on the screen at MS since 1970."""
    ms: int
    windows: list[Window]

    def counts(self) -> Counter:
        return Counter(window.owner for window in self.windows)


class Gain(NamedTuple):
    """An owner that had more windows than before the probe, the layers it had them on, and since when."""
    owner: str
    before: int
    most: int
    layers: tuple[int, ...]
    ms: int


def parse_samples(text: str) -> list[Sample]:
    """The helper's output as samples; raises on a line that is not its."""
    samples: list[Sample] = []
    for line in text.splitlines():
        fields = line.split("\t")
        if len(fields) == 2 and fields[0] == "sample":
            samples.append(Sample(int(fields[1]), []))
        elif len(fields) == 4 and fields[0] == "window" and samples:
            samples[-1].windows.append(Window(fields[3], int(fields[2])))
        else:
            raise core.ProbeFailed(f"the window watch wrote a line that is not its own: {len(fields)} fields")
    return samples


def split(samples: list[Sample], started: int) -> tuple[list[Sample], list[Sample]]:
    """SAMPLES from before the probe STARTED (ms), and from then on."""
    return [sample for sample in samples if sample.ms < started], [sample for sample in samples if sample.ms >= started]


def watched(samples: list[Sample], started: int) -> bool:
    """Whether there is a sample to compare with and one to compare."""
    return all(split(samples, started))


def most_of(samples: list[Sample]) -> Counter:
    """The most windows each owner had at once."""
    most: Counter = Counter()
    for sample in samples:
        most |= sample.counts()
    return most


def gains(samples: list[Sample], started: int) -> list[Gain]:
    """Each owner with more windows at some sample than in the last one before the probe STARTED."""
    before, after = split(samples, started)
    had, most = before[-1].counts(), most_of(after)
    found = []
    for owner in sorted(owner for owner in most if most[owner] > had[owner]):
        first = next(sample for sample in after if sample.counts()[owner] > had[owner])
        layers = tuple(sorted({window.layer for window in first.windows if window.owner == owner}))
        found.append(Gain(owner, had[owner], most[owner], layers, first.ms))
    return found


def screen_row(samples: list[Sample], started: int) -> Row:
    """The windows on the screen while the probe ran as a case's row. A case that was not watched is no
    pass."""
    expected = "no window of another process appears"
    before, after = split(samples, started)
    if not watched(samples, started):
        return Row("the screen", "-", f"{len(before)} samples before the start, {len(after)} after", expected, False)
    had, most = before[-1].counts(), most_of(after)
    known = {name for names in EXPECTED.values() for name in names}
    others = [gain for gain in gains(samples, started) if gain.owner not in known]
    said = [f"{who} {sum(had[name] for name in names)} before, {sum(most[name] for name in names)} at most"
            for who, names in EXPECTED.items()]
    said += [f"{gain.owner if gain.owner in SYSTEM else 'another application'} {gain.before} before,"
             f" {gain.most} at most (layers {', '.join(map(str, gain.layers))},"
             f" {(gain.ms - started) / 1000:.1f} s after the start)" for gain in others]
    gap = max(later.ms - earlier.ms for earlier, later in zip(samples, samples[1:]))
    return Row("the screen", "-", f"{'; '.join(said)}; {len(set(most) - known)} other owners seen, {len(others)} with"
               f" more windows than before; {len(after)} samples, {gap} ms apart at most", expected, not others)


def compile_args(helper: Path) -> list:
    """The command that compiles the helper for this Mac. The linker's own ad hoc seal is its only one."""
    return ["xcrun", "--sdk", "macosx", "clang", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", SOURCE, "-o",
            helper, "-framework", "CoreGraphics", "-framework", "CoreFoundation"]


def output_of(folders: core.Folders) -> Path:
    return folders.work / FOLDER / "windows.txt"


def samples_of(folders: core.Folders) -> list[Sample]:
    """What the last watch saw."""
    return parse_samples(output_of(folders).read_text(encoding="utf-8"))


def wait_for_samples(helper: subprocess.Popen, output: Path) -> None:
    """Return once HELPER has written a whole sample, which a second one's beginning shows."""
    deadline = time.monotonic() + READY_SECONDS
    while output.read_text(encoding="utf-8").count("sample\t") < 2:
        if helper.poll() is not None or time.monotonic() > deadline:
            raise core.ProbeFailed(f"the window watch gave no sample in {READY_SECONDS} s (exit {helper.poll()})")
        time.sleep(0.05)


@contextlib.contextmanager
def watching(folders: core.Folders) -> Iterator[None]:
    """The screen is watched meanwhile, from a sample before the body to one after it."""
    output = output_of(folders)
    output.parent.mkdir(parents=True, exist_ok=True)
    binary = output.parent / "update_probe_windows"
    package_macos.run(*compile_args(binary))
    with output.open("w", encoding="utf-8") as file:
        helper = subprocess.Popen([str(binary), str(SAMPLE_MS), str(WATCH_SECONDS)], stdin=subprocess.PIPE,
                                  stdout=file)
    try:
        wait_for_samples(helper, output)
        yield
        helper.stdin.close()
        if helper.wait(timeout=READY_SECONDS) != 0:
            raise core.ProbeFailed(f"the window watch ended early (exit {helper.returncode})")
    except subprocess.TimeoutExpired as error:
        raise core.ProbeFailed(f"the window watch had not ended after {READY_SECONDS} s") from error
    finally:
        if helper.poll() is None:
            helper.kill()
            helper.wait()


def print_gains(samples: list[Sample], started: int) -> None:
    """Every owner that gained a window, by name: for the terminal, never for a tracked file."""
    if not watched(samples, started):
        return
    for gain in gains(samples, started):
        when = time.strftime("%H:%M:%S", time.localtime(gain.ms / 1000))
        print(f"on the screen: {gain.owner}: {gain.before} windows before, {gain.most} at most, layers"
              f" {gain.layers}, from {when}")
