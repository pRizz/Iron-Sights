"""Notarize and staple the macOS app or its disk image, then check Gatekeeper's verdict.

MAC-006 (scripts/port/macos_mac_006.md, Task 2). Apple's notary service must accept a Developer ID
signed download before Gatekeeper opens it with a double click. The app is notarized first and
stapled, so a copy dragged out of the image opens offline on its first launch too; then the image
made from the stapled app is notarized and stapled (decision 2).

    python3 scripts/port/notarize_macos.py app "build/mac/dist/Iron Sights.app" --keychain-profile iron-sights
    python3 scripts/port/notarize_macos.py image build/mac/dist/Iron-Sights-macos-arm64.dmg

The credential is a notarytool keychain profile on the Mac (--keychain-profile), or in CI an App
Store Connect API key named by MACOS_NOTARY_KEY_ID, MACOS_NOTARY_ISSUER_ID and
MACOS_NOTARY_KEY_PATH. It refuses to run with neither, and never prints a credential: the command
lines it shows have them replaced. Each submission waits up to --timeout-minutes (30, decision 3);
past that, or on any status but Accepted, it prints the service's log of issues and fails. After
stapling, `stapler validate` must pass and `spctl` must say accepted with
source=Notarized Developer ID.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

KEY_VARIABLES = ("MACOS_NOTARY_KEY_ID", "MACOS_NOTARY_ISSUER_ID", "MACOS_NOTARY_KEY_PATH")
TIMEOUT_MINUTES = 30
# notarytool's own --timeout stops the wait; this outer limit only catches a tool that hangs.
SLACK_SECONDS = 300
QUICK_SECONDS = 300
NOTARIZED = "source=Notarized Developer ID"
HIDDEN = "(hidden)"


def credential_args(maybe_profile: str | None, environment: dict) -> list:
    """notarytool's credential arguments: the keychain profile, else the API key's three
    variables. Raises, naming only the variables, when neither is complete."""
    if maybe_profile:
        return ["--keychain-profile", maybe_profile]
    missing = [name for name in KEY_VARIABLES if not environment.get(name)]
    if len(missing) == len(KEY_VARIABLES):
        raise ValueError("no notary credential: give --keychain-profile NAME, or set "
                         + ", ".join(KEY_VARIABLES))
    if missing:
        raise ValueError("the notary API key is incomplete: " + ", ".join(missing) + " not set")
    key_path = Path(environment["MACOS_NOTARY_KEY_PATH"])
    if not key_path.is_file():
        raise ValueError("MACOS_NOTARY_KEY_PATH names no file")
    return ["--key", str(key_path), "--key-id", environment["MACOS_NOTARY_KEY_ID"],
            "--issuer", environment["MACOS_NOTARY_ISSUER_ID"]]


def shown(args: list, credentials: list) -> str:
    """ARGS as a line to print, with every credential value replaced."""
    secret = {credentials[index] for index in range(1, len(credentials), 2)}
    return " ".join(HIDDEN if str(arg) in secret else str(arg) for arg in args)


def zip_args(app: Path, archive: Path) -> list:
    """The archive notarytool takes for an app: ditto keeps the bundle's signature intact."""
    return ["ditto", "-c", "-k", "--keepParent", app, archive]


def submit_args(path: Path, credentials: list, minutes: int) -> list:
    return ["xcrun", "notarytool", "submit", path, *credentials, "--wait", "--timeout", f"{minutes}m",
            "--output-format", "json"]


def log_args(submission_id: str, credentials: list) -> list:
    return ["xcrun", "notarytool", "log", submission_id, *credentials]


def staple_args(path: Path) -> list:
    return ["xcrun", "stapler", "staple", path]


def validate_args(path: Path) -> list:
    return ["xcrun", "stapler", "validate", path]


def spctl_args(path: Path, kind: str) -> list:
    """Gatekeeper's assessment: an app is assessed for running, an image for opening."""
    if kind == "app":
        return ["spctl", "--assess", "--type", "execute", "-vv", path]
    return ["spctl", "--assess", "--type", "open", "--context", "context:primary-signature", "-vv", path]


def last_json(text: str) -> dict | None:
    """The last line of TEXT that is a JSON object; notarytool prints its result that way."""
    for line in reversed(text.splitlines()):
        line = line.strip()
        if line.startswith("{"):
            try:
                return json.loads(line)
            except json.JSONDecodeError:
                continue
    return None


def submission(stdout: str) -> tuple:
    """The submission's id and status from `notarytool submit --output-format json`; the status
    is None when notarytool printed no result (it stopped before the service answered)."""
    result = last_json(stdout) or {}
    return result.get("id"), result.get("status")


def log_issues(text: str) -> list:
    """The issues in a notarization log, one line each, or the log's summary when it has none."""
    try:
        log = json.loads(text)
    except json.JSONDecodeError:
        return text.strip().splitlines()[:20] or ["the service returned no log"]
    issues = log.get("issues") or []
    lines = [f"{issue.get('severity', '?')}: {issue.get('path', '?')}: {issue.get('message', '?')}"
             for issue in issues]
    return lines or [f"status {log.get('status')!r}: {log.get('statusSummary', 'no summary')}"]


def spctl_problems(returncode: int, text: str, path: Path) -> list:
    """What is wrong with Gatekeeper's verdict on PATH, from spctl's status and text."""
    lines = [line.strip() for line in text.splitlines() if line.strip()]
    if returncode == 0 and any(line.endswith(": accepted") for line in lines) and NOTARIZED in lines:
        return []
    return [f"spctl does not accept {path.name} as notarized: " + " / ".join(lines[:3])]


def run(args: list, credentials: list, seconds: int) -> subprocess.CompletedProcess:
    print("+ " + shown(args, credentials), flush=True)
    return subprocess.run([str(arg) for arg in args], capture_output=True, text=True, timeout=seconds)


def submit(path: Path, credentials: list, minutes: int) -> list:
    """Submit PATH and wait; on any outcome but Accepted, the problems with the service's log."""
    result = run(submit_args(path, credentials, minutes), credentials, minutes * 60 + SLACK_SECONDS)
    submission_id, status = submission(result.stdout)
    print(f"notarize_macos: submission {submission_id}: {status}", flush=True)
    if status == "Accepted" and result.returncode == 0:
        return []
    if submission_id is None:
        detail = (result.stderr.strip() or result.stdout.strip()).splitlines()[:3]
        return [f"notarytool submit failed (exit {result.returncode}): " + " / ".join(detail)]
    if status in (None, "In Progress"):
        return [f"submission {submission_id} was not finished after {minutes} minutes"]
    log = run(log_args(submission_id, credentials), credentials, QUICK_SECONDS)
    return [f"submission {submission_id}: {status}"] + log_issues(log.stdout)


def notarize(path: Path, kind: str, credentials: list, minutes: int) -> list:
    """Notarize and staple the app or image PATH, then check the ticket and Gatekeeper."""
    if kind == "app":
        with tempfile.TemporaryDirectory(prefix="notarize ") as folder:
            archive = Path(folder) / (path.stem + ".zip")
            zipped = run(zip_args(path, archive), credentials, QUICK_SECONDS)
            if zipped.returncode != 0:
                return [f"ditto could not archive {path.name}: {zipped.stderr.strip()}"]
            problems = submit(archive, credentials, minutes)
    else:
        problems = submit(path, credentials, minutes)
    if problems:
        return problems
    for args in (staple_args(path), validate_args(path)):
        result = run(args, credentials, QUICK_SECONDS)
        if result.returncode != 0:
            return [f"{args[1]} {args[2]} failed: {(result.stdout + result.stderr).strip()}"]
    verdict = run(spctl_args(path, kind), credentials, QUICK_SECONDS)
    return spctl_problems(verdict.returncode, verdict.stdout + verdict.stderr, path)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("kind", choices=("app", "image"))
    parser.add_argument("path", type=Path)
    parser.add_argument("--keychain-profile", help="a notarytool profile stored on this Mac")
    parser.add_argument("--timeout-minutes", type=int, default=TIMEOUT_MINUTES)
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("notarization runs on a Mac")
    try:
        credentials = credential_args(args.keychain_profile, os.environ)
    except ValueError as error:
        parser.error(str(error))
    problems = notarize(args.path.resolve(strict=True), args.kind, credentials, args.timeout_minutes)
    for problem in problems:
        print(f"notarize_macos: {problem}", file=sys.stderr)
    if problems:
        return 1
    print(f"notarize_macos: {args.path.name} is notarized, stapled and accepted")
    return 0


if __name__ == "__main__":
    sys.exit(main())
