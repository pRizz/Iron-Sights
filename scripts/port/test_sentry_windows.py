"""ROM-free Windows tests against the actual player executable and MSVC SDK."""
import argparse
import http.server
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import threading
import tempfile
import time
import zipfile


class Receiver(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        if self.server.reject_uploads:
            # Simulate a broken connection, without an HTTP response.
            self.close_connection = True
            return
        self.server.envelopes.append(body)
        self.send_response(200)
        self.end_headers()
        self.wfile.write(b"{}")

    def log_message(self, *args):
        pass


def crash_log(directory):
    """The run's crash log. Since the merge of upstream 1.1.0 (FORK-148) each crash writes a dated
    Data/Logs/crash-DATE_TIME.log and names it in crash-latest.txt; a build from before it wrote crash.log."""
    logs = directory / "Data/Logs"
    latest = logs / "crash-latest.txt"
    if latest.is_file():
        return logs / latest.read_text().split()[0]
    return logs / "crash.log"


def run(exe, directory, receiver, arguments, overrides=None):
    env = {key: value for key, value in os.environ.items() if not key.startswith("GE_")}
    env.update(GE_SENTRY_DSN=f"http://public@127.0.0.1:{receiver.server_port}/1",
               GE_SENTRY_ENVIRONMENT="windows-ci-smoke", GE_SENTRY_DEBUG="1")
    env.update(overrides or {})
    with (directory / "stdout.log").open("wb") as output, (directory / "stderr.log").open("wb") as errors:
        return subprocess.run([str(exe), *arguments], cwd=directory, env=env,
                              stdout=output, stderr=errors, timeout=30,
                              creationflags=subprocess.CREATE_NO_WINDOW).returncode


def pe_architecture(executable):
    """The crash image's `arch` and the event's `architecture` tag a Windows exe implies, from its
    PE machine field (WIN64-003): ("x86", "i686") or ("x86_64", "x86_64")."""
    data = executable.read_bytes()
    pe = int.from_bytes(data[0x3C:0x40], "little")
    machine = int.from_bytes(data[pe + 4:pe + 6], "little")
    return {0x14C: ("x86", "i686"), 0x8664: ("x86_64", "x86_64")}[machine]


def check_fault(event, name, executable):
    """The game's own description of a call through a null pointer (issue #29): Sentry's walk
    gave its thread no frame, so the report carries the caller and the thread itself."""
    extra = event["extra"]
    assert extra["code"] == "0xc0000005", (name, extra)
    assert extra["access"].endswith(" of 0x0"), (name, extra)
    frames = extra["frames"]
    assert frames[0] == "?+0x0" and frames[1].startswith("IronSights.exe+0x"), (name, frames)
    if pe_architecture(executable)[1] == "x86_64":
        assert extra["access"].startswith("EXECUTE"), (name, extra)
        assert len(frames) >= 3, (name, frames)  # the unwind walk goes on past the caller
    expected = "not main, ge-test-crash)" if name == "null-call-thread" else "(main)"
    assert extra["thread"].startswith("thread ") and extra["thread"].endswith(expected), (name, extra)


def check_stall(event):
    """A freeze found by the game's own watchdog: the report has the stack of the main thread and
    of the render thread it waits for, as stack traces Sentry can resolve and as text."""
    assert event["logger"] == "watchdog" and event["level"] == "error"
    extra = event["extra"]
    assert extra["why"] == "frames frozen" and extra["frame"] == 1, extra
    assert 4 <= extra["seconds"] < 30, extra
    assert all(isinstance(extra[key], int) for key in ("stage", "menu")) and "pools" in extra, extra
    image = next(item for item in event["debug_meta"]["images"] if item["code_file"].endswith("IronSights.exe"))
    base = int(image["image_addr"], 16)
    threads = event["threads"]["values"]
    assert [(thread["name"], thread["current"]) for thread in threads] == [("main", False), ("ge-render", True)], threads
    assert extra["stuck"] == "ge-render", extra  # on a job, so the main thread only waits for it
    for thread in threads:
        # Sentry lists a stack oldest frame first; the text is innermost first.
        addresses = [int(frame["instruction_addr"], 16) for frame in reversed(thread["stacktrace"]["frames"])]
        text = extra[thread["name"]]
        assert len(text) == len(addresses) >= 3, (thread, text)
        game = [(address, line) for address, line in zip(addresses, text) if line.startswith("IronSights.exe+")]
        assert game, (thread["name"], text)  # the walk leaves Windows' own wait and reaches the game
        for address, line in game:
            assert address - base == int(line.split("+")[1], 16) < image["image_size"], (thread["name"], line)


def check_slow_step(event):
    """A slow step within its own time is no freeze: the game lived through 9 s of one. A second
    step that never returned was reported once its 4 s were over, by name."""
    extra = event["extra"]
    assert event["logger"] == "watchdog" and extra["why"] == "frames frozen", extra
    assert 13 <= extra["seconds"] < 40, extra  # 9 s of the first step, then the second's 4
    assert extra["overdue"].startswith("testing a stuck step, ") and extra["overdue"].endswith(" s of 4"), extra
    assert extra["stuck"] == "main", extra


def remove_when_released(path, seconds=20):
    """Delete a program that may still run: Sentry's helper, sentry-crash.exe, leaves only when it
    next looks for the game, seconds after the stall watchdog ended it."""
    deadline = time.monotonic() + seconds
    while True:
        try:
            path.unlink()
            return
        except PermissionError:
            if time.monotonic() > deadline:
                raise
            time.sleep(0.1)


def check(package, build, output):
    if os.name != "nt":
        raise RuntimeError("Run this integration suite on Windows")
    output.mkdir(parents=True, exist_ok=True)
    report_root = output
    output = Path(tempfile.mkdtemp(prefix="run-", dir=output)).resolve()
    (report_root / "latest-run.txt").write_text(str(output) + "\n")
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Receiver)
    server.envelopes = []
    server.reject_uploads = False
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    cases = []
    try:
        for name in ("enabled", "optout", "missing-sdk", "override-off", "healthy", "toggle-off", "readonly-toggle-off", "watchdog",
                     "slow-step", "null-call", "null-call-thread"):
            directory = output / name
            directory.mkdir(exist_ok=True)
            if package:
                with zipfile.ZipFile(package) as archive:
                    archive.extractall(directory)
            else:
                # SDL3.dll since the merge of upstream 1.1.0 (FORK-148); SDL2.dll for a build from before it
                sdl = "SDL3.dll" if (build / "SDL3.dll").exists() else "SDL2.dll"
                for filename in ("IronSights.exe", sdl, "sentry.dll", "sentry-crash.exe", "sentry-wer.dll"):
                    shutil.copy2(build / filename, directory / filename)
            exe = directory / "IronSights.exe"
            if name == "optout":
                (directory / "midas.ini").write_text("[diagnostics]\ncrash_reporting=0\n")
                queued = directory / "Data/CrashReports/cache"
                queued.mkdir(parents=True, exist_ok=True)
                (queued / "old.envelope").write_bytes(b"must be discarded")
            if name == "missing-sdk":
                (directory / "sentry.dll").unlink()
            if name == "readonly-toggle-off":
                (directory / "midas.ini").write_text("[diagnostics]\ncrash_reporting=1\n")
                (directory / "midas.ini").chmod(stat.S_IREAD)
            before = len(server.envelopes)
            arguments = ["--test-crash-reporting"] if name in ("enabled", "optout", "override-off") else ["--check-crash-reporting"]
            if name in ("toggle-off", "readonly-toggle-off"):
                arguments = ["--test-crash-reporting-optout"]
            if name == "watchdog":
                arguments = ["--test-stall-reporting"]
            if name == "slow-step":
                arguments = ["--test-stall-slow-step"]
            if name.startswith("null-call"):
                arguments = ["--test-crash-" + name]
            overrides = {"GE_CRASH_REPORTING": "0"} if name == "override-off" else {}
            code = run(exe, directory, server, arguments, overrides)
            if name in ("enabled", "null-call", "null-call-thread"):
                deadline = time.monotonic() + 5
                while len(server.envelopes) == before and time.monotonic() < deadline:
                    time.sleep(0.05)
            count = len(server.envelopes) - before
            assert count == (1 if name in ("enabled", "watchdog", "slow-step", "null-call", "null-call-thread") else 0), (name, count)
            if name == "watchdog":
                check_stall(json.loads(server.envelopes[-1].split(b"\n")[2]))
                (output / "stall.envelope").write_bytes(server.envelopes[-1])
                assert "ge: STALL thread ge-render" in crash_log(directory).read_text()
            if name == "slow-step":
                check_slow_step(json.loads(server.envelopes[-1].split(b"\n")[2]))
            if name.startswith("null-call"):
                check_fault(json.loads(server.envelopes[-1].split(b"\n")[2]), name, exe)
            if arguments[0].startswith("--test-crash-"):
                assert code != 0, (name, code)
                assert crash_log(directory).is_file(), name
            else:
                assert code == (3 if name in ("watchdog", "slow-step") else 0), (name, code)  # the watchdog's own exit
            if name == "optout":
                assert not (directory / "Data/CrashReports/cache/old.envelope").exists()
            if name == "toggle-off":
                assert "crash_reporting=0" in (directory / "midas.ini").read_text()
            cases.append(dict(case=name, exit_code=code, uploads=count))
        # Arrange: an enabled crash while the ingestion service is unavailable.
        directory = output / "offline-retry"
        directory.mkdir(exist_ok=True)
        if package:
            with zipfile.ZipFile(package) as archive:
                archive.extractall(directory)
        else:
            sdl = "SDL3.dll" if (build / "SDL3.dll").exists() else "SDL2.dll"
            for filename in ("IronSights.exe", sdl, "sentry.dll", "sentry-crash.exe", "sentry-wer.dll"):
                shutil.copy2(build / filename, directory / filename)
        server.reject_uploads = True
        before = len(server.envelopes)
        # Act: crash, restore connectivity, then restart normally.
        code = run(directory / "IronSights.exe", directory, server, ["--test-crash-reporting"])
        assert code != 0
        deadline = time.monotonic() + 10
        queued = []
        while not queued and time.monotonic() < deadline:
            queued = list((directory / "Data/CrashReports").rglob("*.envelope"))
            time.sleep(0.1)
        assert queued, "Offline crash was not persisted"
        server.reject_uploads = False
        assert run(directory / "IronSights.exe", directory, server, ["--check-crash-reporting"]) == 0
        # Assert: exactly one queued event arrives on restart.
        assert len(server.envelopes) - before == 1, "Offline retry lost or duplicated the event"
        cases.append(dict(case="offline-retry", exit_code=code, uploads=1))
        envelope = server.envelopes[0]
        lines = envelope.split(b"\n")
        assert json.loads(lines[1])["type"] == "event"
        event = json.loads(lines[2])
        assert event["level"] == "fatal"
        assert event["platform"] == "native"
        assert event["release"].startswith("iron-sights@")
        assert all(isinstance(event["extra"][key], int) for key in ("stage", "menu", "frame"))
        assert "crash test: 20 now, 30 peak of 100 bytes, 1 refused" in event["extra"]["pools"], event["extra"]
        images = event["debug_meta"]["images"]
        image = next(item for item in images if item["code_file"].endswith("IronSights.exe"))
        arch, tag = pe_architecture(directory / "IronSights.exe")
        assert image["arch"] == arch and image.get("debug_id", "").strip("0-"), (image["arch"], arch)
        assert event["tags"]["architecture"] == tag, event.get("tags")
        assert b'"type":"attachment"' not in envelope
        (output / "captured.envelope").write_bytes(envelope)
        result = json.dumps(dict(cases=cases, event_id=event["event_id"],
            debug_id=image["debug_id"], bytes=len(envelope)), indent=2) + "\n"
        (output / "results.json").write_text(result)
        (report_root / "results.json").write_text(result)
        print(json.dumps(cases))
    finally:
        server.shutdown()
        server.server_close()
        thread.join(timeout=5)
        # Audit copies are temporary; retain only logs and captured diagnostics.
        for path in output.glob("*/*"):
            if path.suffix.lower() in (".exe", ".dll"):
                remove_when_released(path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--package", type=Path)
    source.add_argument("--build", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    check(args.package, args.build, args.output)
