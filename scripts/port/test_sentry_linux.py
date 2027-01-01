"""ROM-free crash/opt-out tests for the packaged Linux ELF, AppImage and Steam Deck ZIP of an architecture."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile
import threading
import time
import uuid
import zipfile
from http.server import ThreadingHTTPServer

import package_identity
from package_linux import TARGETS, flavors, output_names
from test_sentry_windows import Receiver


def assert_no_artwork(names):
    # Third-party texture packs are external mods the player adds, never release contents;
    # nor are the Enhanced fonts the game downloads on request (FORK-052).
    assert not any("Data/TexturePacks" in name or "Data/FontPacks" in name for name in names)


# Everything a package's Data folder holds (package_linux.py): its README and the shader list the game
# prewarms. A save, profile, suspend image or ROM put under Data/ is refused by its path.
PACKAGED_DATA = {"README.txt", "shaders_base.txt"}


def data_entries(names):
    """The paths under the Data folder among NAMES, relative to it; the folder itself is left out."""
    entries = set()
    for name in names:
        parts = Path(name).parts
        if "Data" in parts and parts[-1] != "Data":
            entries.add("/".join(parts[parts.index("Data") + 1:]))
    return entries


def assert_allowlisted(names):
    """No settings, ROM, debug file or crash envelope, and no texture or font pack, is packaged, and
    Data/ holds exactly PACKAGED_DATA."""
    names = list(names)
    assert not any(Path(n).name == "midas.ini" or n.endswith((".z64", ".n64", ".v64", ".debug", ".envelope")) for n in names)
    assert_no_artwork(names)
    entries = data_entries(names)
    assert entries == PACKAGED_DATA, ("Data/ must hold exactly " + ", ".join(sorted(PACKAGED_DATA)),
                                      "unexpected: " + ", ".join(sorted(entries - PACKAGED_DATA)),
                                      "missing: " + ", ".join(sorted(PACKAGED_DATA - entries)))


def build_id(path):
    """The GNU build id note of an ELF file, as lowercase hex, read with `readelf -n`."""
    notes = subprocess.run(["readelf", "-n", str(path)], capture_output=True, text=True,
                           check=True, timeout=30).stdout
    match = re.search(r"Build ID: ([0-9a-f]+)", notes)
    assert match, ("no GNU build id note", str(path))
    return match.group(1)


def sentry_debug_id(build):
    """Sentry's debug id for an ELF build id: its first 16 bytes as a GUID with
    little-endian first fields, at both architectures."""
    return str(uuid.UUID(bytes_le=bytes.fromhex(build)[:16]))


def assert_symbolicable(event, debug_file):
    """The event names the game's image by the build id of its debug file, and
    a frame of the crash lies inside that image, so the upload can symbolicate it."""
    image = next(image for image in event["debug_meta"]["images"] if image["code_file"].endswith("/IronSights"))
    assert image["debug_id"] == sentry_debug_id(build_id(debug_file)), (image, str(debug_file))
    start = int(image["image_addr"], 16)
    end = start + image["image_size"]
    stacks = [value.get("stacktrace", {}) for key in ("exception", "threads")
              for value in event.get(key, {}).get("values", [])]
    addresses = [int(frame["instruction_addr"], 16) for stack in stacks for frame in stack.get("frames", [])]
    assert any(start <= address < end for address in addresses), (image, [hex(a) for a in addresses])
    return image


def wait_upload(server, count, seconds=6):
    deadline = time.monotonic() + seconds
    while len(server.envelopes) < count and time.monotonic() < deadline:
        time.sleep(0.05)


def run(exe, directory, server, args, overrides=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith("GE_")}
    env.pop("LD_LIBRARY_PATH", None)  # Exercise the shipped ELF's relative RUNPATH.
    env.update(GE_SENTRY_DSN=f"http://public@127.0.0.1:{server.server_port}/1",
               GE_SENTRY_ENVIRONMENT="linux-ci-smoke", GE_SENTRY_DEBUG="1")
    env.update(overrides or {})
    with (directory / "stdout.log").open("wb") as out, (directory / "stderr.log").open("wb") as err:
        return subprocess.run([str(exe), *args], env=env, cwd=directory,
                              stdout=out, stderr=err, timeout=30).returncode


def check(package, appimage, steamdeck, output, arch="i686"):
    target, names_of = TARGETS[arch], output_names(TARGETS[arch])
    folder, deck_folder = names_of["folder"], names_of["steamdeck_folder"]
    flavor = flavors(target)
    # The packager's build folder holds the split debug files beside its dist/.
    debug_file = package.resolve().parent.parent / "symbols/IronSights.debug"
    assert debug_file.is_file(), ("missing debug file", str(debug_file))
    output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="run-", dir=output)).resolve()
    server = ThreadingHTTPServer(("127.0.0.1", 0), Receiver)
    server.envelopes, server.reject_uploads = [], False
    threading.Thread(target=server.serve_forever, daemon=True).start()
    cases = []
    try:
        with tarfile.open(package) as stream:
            names = stream.getnames()
            assert_allowlisted(names)
            assert stream.getmember(folder + "/IronSights").mode & 0o111
            game = stream.extractfile(folder + "/IronSights").read()
            files = {member.name: stream.extractfile(member).read() for member in stream.getmembers() if member.isfile()}
            package_identity.check(package_identity.strip_folder(files, folder), flavor["tarball"])
            elf = game[:20]
            assert elf[:5] == b"\x7fELF" + bytes([target.elf_class]) and elf[18:20] == target.elf_machine.to_bytes(2, "little")
        with zipfile.ZipFile(steamdeck) as stream:
            names = stream.namelist()
            prefix = deck_folder + "/"
            assert all(name.startswith(prefix) and ".." not in Path(name).parts for name in names)
            assert_allowlisted(names)
            files = {name: stream.read(name) for name in names if not name.endswith("/")}
            package_identity.check(package_identity.strip_folder(files, deck_folder), flavor["steamdeck"])
            assert hashlib.sha256(stream.read(prefix + "IronSights")).digest() == hashlib.sha256(game).digest()
            sums = dict(line.split("  ", 1)[::-1] for line in stream.read(prefix + "SHA256SUMS.txt").decode().splitlines())
            for name in ("run.sh", "STEAM-DECK.txt", "set-steam-art.py", "iron-sights.png", "steam-art/cover.png",
                         "steam-art/banner.png", "steam-art/hero.png", "steam-art/logo.png"):
                assert hashlib.sha256(stream.read(prefix + name)).hexdigest() == sums[name]
        # Verify the actual squashfs contents, not just the tarball input tree.
        extracted = work / "appimage-contents"
        extracted.mkdir()
        subprocess.run([str(appimage.resolve()), "--appimage-extract"], cwd=extracted,
                       stdout=subprocess.DEVNULL, check=True, timeout=60)
        contents = extracted / "squashfs-root"
        assert_allowlisted(path.relative_to(contents).as_posix() for path in contents.rglob("*"))
        package_identity.check({path.relative_to(contents).as_posix(): path.read_bytes()
                                for path in contents.rglob("*") if path.is_file()}, flavor["appimage"])
        for name in ("enabled", "healthy", "optout", "toggle-off", "override-off", "missing-sdk", "symlink-cache", "offline-retry", "appimage", "steamdeck"):
            directory = work / name
            directory.mkdir()
            if name == "steamdeck":
                with zipfile.ZipFile(steamdeck) as stream:
                    stream.extractall(directory)
                directory = directory / deck_folder
                exe = directory / "run.sh"
                exe.chmod(0o755)
            else:
                with tarfile.open(package) as stream:
                    stream.extractall(directory)
                directory = directory / folder
                exe = directory / "IronSights"
            args = ["--test-crash-reporting"]
            overrides = {}
            if name == "healthy": args = ["--check-crash-reporting"]
            if name == "optout":
                (directory / "midas.ini").write_text("[diagnostics]\ncrash_reporting=0\n[display]\nwidth=800\n")
                pending = directory / "Data/CrashReports/queued"
                pending.mkdir(parents=True)
                (pending / "old.envelope").write_text("discard on opt-out")
            if name == "toggle-off": args = ["--test-crash-reporting-optout"]
            if name == "override-off": overrides = {"GE_CRASH_REPORTING": "0"}
            if name == "missing-sdk":
                (directory / "lib/libsentry.so").unlink()
                args = ["--check-crash-reporting"]
            if name == "symlink-cache":
                outside = work / "outside"
                outside.mkdir()
                (outside / "keep").write_text("never delete")
                (directory / "Data/CrashReports").symlink_to(outside, target_is_directory=True)
                (directory / "midas.ini").write_text("[diagnostics]\ncrash_reporting=0\n")
                args = ["--check-crash-reporting"]
            if name == "offline-retry": server.reject_uploads = True
            if name == "appimage":
                exe = appimage.resolve()
                args = ["--appimage-extract-and-run", "--test-crash-reporting"]
                overrides = dict(GE_DATA_ROOT=str(directory / "appimage-data"), XDG_DATA_HOME=str(directory / "unused-xdg"))
            before = len(server.envelopes)
            code = run(exe, directory, server, args, overrides)
            if name == "offline-retry":
                time.sleep(2)
                assert len(server.envelopes) == before
                server.reject_uploads = False
                assert run(exe, directory, server, ["--check-crash-reporting"]) == 0
            expected = int(name in ("enabled", "offline-retry", "appimage", "steamdeck"))
            wait_upload(server, before + expected)
            assert len(server.envelopes) - before == expected, (name, code, (directory / "stderr.log").read_text()[-2000:])
            assert (code == 0) == (name in ("healthy", "missing-sdk", "symlink-cache")), (name, code)
            if name == "toggle-off": assert "crash_reporting=0" in (directory / "midas.ini").read_text().replace(" ", "")
            if name == "optout": assert not list((directory / "Data/CrashReports").rglob("*.envelope"))
            if name == "symlink-cache": assert (work / "outside/keep").read_text() == "never delete"
            if name == "appimage":
                assert (directory / "appimage-data/Data/shaders_base.txt").is_file()
                assert not (directory / "appimage-data/Data/TexturePacks").exists()
                assert not (directory / "unused-xdg").exists()
            cases.append(dict(case=name, exit_code=code, uploads=expected))
        body = server.envelopes[0]
        if body[:2] == b"\x1f\x8b": body = gzip.decompress(body)
        lines = body.splitlines()
        event = next(json.loads(lines[i + 1]) for i in range(1, len(lines)-1) if json.loads(lines[i]).get("type") == "event")
        (output / "captured-event.json").write_text(json.dumps(event, indent=2) + "\n")
        assert b'"type":"attachment"' not in body.replace(b" ", b"")
        assert event["level"] == "fatal" and event["release"].startswith("iron-sights@")
        assert "crash test: 20 now, 30 peak of 100 bytes, 1 refused" in event["extra"].pop("pools")
        assert event["extra"] == dict(stage=90, menu=-1, frame=0)
        image = assert_symbolicable(event, debug_file)
        assert event["tags"]["architecture"] == target.suffix
        result = dict(cases=cases, event_id=event["event_id"], debug_id=image["debug_id"], bytes=len(body))
        (output / "results.json").write_text(json.dumps(result, indent=2) + "\n")
        print(json.dumps(result, indent=2))
    finally:
        server.shutdown()
        # mkdtemp/SDK queues are private (0700). Preserve useful diagnostics in
        # one readable artifact; do not leave root-owned runtime copies for the
        # host Actions uploader to traverse after a Docker test.
        with zipfile.ZipFile(output / ("logs-" + work.name + ".zip"), "w", zipfile.ZIP_DEFLATED) as archive:
            for path in work.rglob("*"):
                if path.is_file() and (path.suffix in (".log", ".json", ".envelope") or path.name == "__sentry-event"):
                    archive.write(path, path.relative_to(work))
        if work.parent != output.resolve():
            raise RuntimeError("Unexpected smoke directory; refusing cleanup")
        shutil.rmtree(work)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arch", choices=sorted(TARGETS), default="i686")
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--appimage", type=Path, required=True)
    parser.add_argument("--steamdeck", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    check(args.package, args.appimage, args.steamdeck, args.output, args.arch)
