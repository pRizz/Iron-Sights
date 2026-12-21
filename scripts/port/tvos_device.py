"""The owner's Apple TV through `xcrun devicectl` (TV-004 Task 2, scripts/port/apple_tv_tv_004.md).

Install, launch with variables and a console, copy files to and from an app's data container,
take a screenshot, uninstall, and list what is installed, what runs and whether the screen is
on. Every call has a deadline and fails with DeviceError naming the call and the device, so a
sleeping television or a lost network never holds a run open (global "Bounded Waits"). devicectl
cannot press the remote: input on the device is the owner's.
"""
import json
import os
from pathlib import Path
import signal
import subprocess
import tempfile
import time

DEVICECTL_SECONDS = 120
# An app with the ROM is about 25 MB, sent over the local network.
INSTALL_SECONDS = 600
# After SIGINT reaches devicectl, which passes it to the app, the app has this long to end.
END_SECONDS = 30
CHILD_PREFIX = "DEVICECTL_CHILD_"
CONTAINER = ("--domain-type", "appDataContainer", "--domain-identifier")
# The game's root in its data container (TV-003 Task 1), the same in the simulator.
CACHES_ROOT = "Library/Caches/Iron Sights"


LAUNCH_FAILED = "The application failed to launch"
ASLEEP = "System is asleep"
SCREEN_OFF = "off"


class DeviceError(RuntimeError):
    """A devicectl call failed or passed its deadline."""


def device_of(arguments) -> str:
    """The device a devicectl command names, for its errors."""
    arguments = [str(argument) for argument in arguments]
    return arguments[arguments.index("--device") + 1] if "--device" in arguments else "?"


def devicectl(*arguments, timeout: float = DEVICECTL_SECONDS) -> str:
    """Run `xcrun devicectl ARGUMENTS` and return its standard output, raising DeviceError naming
    the call and the device on a non-zero exit or after TIMEOUT seconds."""
    command = ["xcrun", "devicectl", *(str(argument) for argument in arguments)]
    call = " ".join(command[2:5])
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise DeviceError(f"devicectl {call} on {device_of(arguments)}: no answer in {timeout:g} s") from None
    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip().splitlines()
        raise DeviceError(f"devicectl {call} on {device_of(arguments)} failed ({result.returncode}): "
                          + (detail[-1] if detail else "no message"))
    return result.stdout


def install(device: str, bundle: Path) -> None:
    """Install BUNDLE on DEVICE, over any earlier copy, whose data container stays."""
    devicectl("device", "install", "app", "--device", device, bundle, timeout=INSTALL_SECONDS)


def uninstall(device: str, bundle_id: str) -> None:
    """Uninstall BUNDLE_ID from DEVICE, with its data container."""
    devicectl("device", "uninstall", "app", "--device", device, bundle_id)


def remove_check_app(device: str, bundle_id: str) -> None:
    """Uninstall the check app BUNDLE_ID, which holds a ROM, from DEVICE when it is there, and make
    sure it is gone; any failure says the ROM may still be on the Apple TV."""
    try:
        if bundle_id in installed(device):
            uninstall(device, bundle_id)
        left = bundle_id in installed(device)
    except DeviceError as error:
        raise DeviceError(f"{bundle_id} may still be installed on {device}, with its ROM ({error}): "
                          "uninstall it") from error
    if left:
        raise DeviceError(f"{bundle_id} is still installed on {device}, with its ROM: uninstall it")


def info(device: str, what: str) -> dict:
    """The result of `devicectl device info WHAT` on DEVICE."""
    with tempfile.TemporaryDirectory() as folder:
        output = Path(folder) / f"{what}.json"
        devicectl("device", "info", what, "--device", device, "--json-output", output, "--quiet")
        return json.loads(output.read_text(encoding="utf-8"))["result"]


def installed(device: str) -> set:
    """The bundle identifiers of the removable apps installed on DEVICE."""
    return {app["bundleIdentifier"] for app in info(device, "apps")["apps"]}


def build_of(device: str, bundle_id: str):
    """BUNDLE_ID's CFBundleVersion on DEVICE, or None when it is not installed."""
    return next((app.get("bundleVersion") for app in info(device, "apps")["apps"]
                 if app["bundleIdentifier"] == bundle_id), None)


def running(device: str) -> list:
    """The executables of DEVICE's processes, as file URLs. An app left in the background, and
    one on a sleeping Apple TV, is still listed."""
    return [process.get("executable", "") for process in info(device, "processes")["runningProcesses"]]


def screen_on(device: str) -> bool:
    """Whether DEVICE was woken by its user. The owner's Apple TV 4K reported backlightState
    "activeOn" awake and "off" asleep (tvOS 27.2.1, 2026-12-21); its one display, TVOut, said
    "off" both times. After an install woke it, it still said "off" with its Home screen showing,
    so False does not mean the television is dark."""
    return info(device, "displays").get("backlightState") != SCREEN_OFF


def copy_from(device: str, bundle_id: str, source: str, destination: Path) -> None:
    """Copy SOURCE, a path in BUNDLE_ID's data container on DEVICE, to DESTINATION."""
    devicectl("device", "copy", "from", "--device", device, *CONTAINER, bundle_id, "--source", source,
              "--destination", destination)


def copy_to(device: str, bundle_id: str, source: Path, destination: str) -> None:
    """Copy SOURCE into BUNDLE_ID's data container on DEVICE at DESTINATION."""
    devicectl("device", "copy", "to", "--device", device, *CONTAINER, bundle_id, "--source", source,
              "--destination", destination)


def activate(device: str, bundle_id: str) -> None:
    """Bring BUNDLE_ID to the front on DEVICE: a running copy comes back as it was, from the
    background (TV-004 Task 5); one not running starts, with no console."""
    devicectl("device", "process", "launch", "--device", device, bundle_id)


def screenshot(device: str, destination: Path) -> None:
    """Save DEVICE's screen to DESTINATION."""
    devicectl("device", "capture", "screenshot", "--device", device, "--destination", destination)


def child_environment(env: dict) -> dict:
    """This process's environment with ENV as the launched app's variables, and no others."""
    base = {key: value for key, value in os.environ.items() if not key.startswith(CHILD_PREFIX)}
    return {**base, **{CHILD_PREFIX + key: str(value) for key, value in env.items()}}


def launch_refusal(console: str) -> str | None:
    """Why devicectl's CONSOLE says the app never started, or None when it did. A sleeping Apple TV
    refuses every launch (TV-004 Task 4), which only its remote can end."""
    if LAUNCH_FAILED not in console:
        return None
    if ASLEEP in console:
        return "the Apple TV is asleep: wake it with its remote, then run again"
    return next((line.strip() for line in console.splitlines() if "NSLocalizedFailureReason" in line),
                LAUNCH_FAILED)


def launch(device: str, bundle_id: str, env: dict, console: Path, seconds: float, before_end=None) -> int:
    """Launch BUNDLE_ID on DEVICE with ENV, its console in CONSOLE, ending any running copy first;
    after SECONDS call BEFORE_END if it is still running, then end it. Returns devicectl's
    status."""
    command = ["xcrun", "devicectl", "device", "process", "launch", "--device", device,
               "--terminate-existing", "--console", bundle_id]
    with console.open("w", encoding="utf-8") as log:
        process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT, env=child_environment(env))
        deadline = time.monotonic() + seconds
        while process.poll() is None and time.monotonic() < deadline:
            time.sleep(0.5)
        log.flush()
        if process.poll() not in (None, 0):
            refusal = launch_refusal(console.read_text(encoding="utf-8", errors="replace"))
            if refusal is not None:
                raise DeviceError(f"{bundle_id} on {device} did not launch: {refusal}")
        if before_end is not None and process.poll() is None:
            before_end()   # only while the app runs: once it ends, the screen is the owner's
        if process.poll() is None:
            process.send_signal(signal.SIGINT)   # devicectl passes it on to the app
        try:
            return process.wait(timeout=END_SECONDS)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=END_SECONDS)
            raise DeviceError(f"{bundle_id} on {device} did not end within {END_SECONDS} s of SIGINT") from None
