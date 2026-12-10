"""The store's check on the owner's Apple TV (TV-004 Task 5, scripts/port/apple_tv_tv_004.md).

`tvos_build.py check-storage --device UDID` installs the check app and calls `check`, which
runs it four times on the Apple TV:
1. CHECK_FRAMES frames, which makes the game's root;
2. with the marker file pushed into the root, CHECK_FRAMES frames, which stores it;
3. with GE_TVOS_PURGE=start, which removes the stored files before the store restores them;
4. with GE_TVOS_PURGE=resume, sent to the background by Settings and brought back, which removes
   them on the return to the foreground for the next scan to restore.
After runs 3 and 4 the marker must be back, and the log must say how many files came back. A
limit warning from tvOS fails the check. The game's log (GE_TVOS_LOG) collects every run.
"""
from pathlib import Path
import re
import time

import tvos_device

SETTINGS = "com.apple.TVSettings"
# A run of CHECK_FRAMES frames ends itself; this bounds one that does not.
RUN_SECONDS = 180
# The resume run: the game reaches its stage, Settings covers it, then it is back for a few scans.
RESUME_SECONDS = 60
AWAY_SECONDS = 8
BACK_SECONDS = 10
RESTORED = re.compile(r"ge: store: restored (\d+), pushed \d+, (\d+) bytes")
EMPTIED = re.compile(r"ge: store: the root was emptied; restored (\d+) files")
LIMIT = "ge: store: the system warned at its limit"


def fetch(device: str, bundle_id: str, source: str, destination: Path) -> str:
    """SOURCE from the app's data container, copied to DESTINATION and read."""
    tvos_device.copy_from(device, bundle_id, source, destination)
    return destination.read_text(encoding="utf-8", errors="replace")


def check(device: str, bundle_id: str, folder: Path, *, root: str, marker: str, marker_text: str,
          frames: int, log: str, env: dict) -> list:
    """Run the check app BUNDLE_ID four times on DEVICE (see above) with ENV, its log LOG in
    Library/Caches; ROOT is the game's root in the data container and MARKER, holding MARKER_TEXT,
    the file that must come back. The files go to FOLDER. Returns the files restored after each
    purge; raises ValueError when one did not come back."""
    marker_file = folder / Path(marker).name
    marker_file.write_text(marker_text, encoding="utf-8")
    counted = dict(env, GE_FRAMES=str(frames))

    def run(name: str, extra: dict, seconds: float = RUN_SECONDS, before_end=None) -> None:
        tvos_device.launch(device, bundle_id, {**counted, **extra}, folder / f"storage-{name}.log", seconds,
                           before_end=before_end)

    def away_and_back() -> None:
        tvos_device.activate(device, SETTINGS)
        time.sleep(AWAY_SECONDS)
        tvos_device.activate(device, bundle_id)
        time.sleep(BACK_SECONDS)

    def marker_back(after: str) -> None:
        if fetch(device, bundle_id, f"{root}/{marker}", folder / "marker.txt") != marker_text:
            raise ValueError(f"the marker {marker} did not come back after the purge at {after}")

    run("first", {})
    tvos_device.copy_to(device, bundle_id, marker_file, f"{root}/{marker}")
    run("second", {})
    run("start", {"GE_TVOS_PURGE": "start"})
    found = RESTORED.findall(fetch(device, bundle_id, f"Library/Caches/{log}", folder / log))
    if not found or int(found[-1][0]) < 1:
        raise ValueError("the purge at start restored nothing: " + (str(found[-1]) if found else "no store line"))
    marker_back("start")
    restored = [int(found[-1][0])]
    print(f"OK: restored {restored[0]} files (purge at start); the store holds {found[-1][1]} bytes")
    counted.pop("GE_FRAMES")
    run("resume", {"GE_TVOS_PURGE": "resume"}, RESUME_SECONDS, away_and_back)
    text = fetch(device, bundle_id, f"Library/Caches/{log}", folder / log)
    emptied = EMPTIED.findall(text)
    if not emptied or int(emptied[-1]) < 1:
        raise ValueError("the purge on resuming restored nothing: no 'the root was emptied' line")
    marker_back("resume")
    restored.append(int(emptied[-1]))
    print(f"OK: restored {restored[1]} files (purge on resuming)")
    if LIMIT in text:
        raise ValueError(f"tvOS warned at the defaults' size limit: {LIMIT}")
    return restored
