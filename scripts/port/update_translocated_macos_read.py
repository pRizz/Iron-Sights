"""The reading half of update_translocated_macos.py (FORK-095, UPD-008 Task 1): the game's update log,
its state and the system's log, as the rows of the gate's table. Nothing here reads a file or runs
anything; test_update_translocated_macos.py tests it on any host.
"""
from pathlib import Path
import re
import sys
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos_checks as package  # noqa: E402  (beside this file)
import update_probe_installed as installed  # noqa: E402

MET, NOT_MET, OWNER, UNREAD = "met", "NOT MET", "for the owner", "unread"
TRANSLOCATION = "/AppTranslocation/"
TOLD = "told the player of the move to "
NOT_DUE = "checked less than 12 hours ago"
CONFIRMED = "build 200 reached the legal screen"
LINE = re.compile(r"^(\d+) build \d+: (.*)$")
SIGNATURE_TIME = re.compile(r"signature check: (\d+) ms")
# The privacy system's words for a refusal or a question. A preflight answered 1 (not decided) is
# neither: it never prompts, and every launch leaves some.
REFUSED = re.compile(r"authValue=0\b|AUTHREQ_PROMPTING|\bdenied\b", re.IGNORECASE)
DENIED = re.compile(rf"\b{package.EXECUTABLE}\(\d+\) deny|"
                    rf"rejected approval request from ({package.EXECUTABLE}|{package.VOLUME_NAME})\b")
# Read at import: update_translocated_macos.py renames the volume while it writes the image.
PROCESS = re.compile(rf"identifier={re.escape(package.IDENTIFIER)}, pid=(\d+)")
SERVICE = re.compile(r"\bservice=(kTCCService\w+)")
ANSWER = re.compile(r"\bauthValue=(\d+)")
SANDBOX_PREDICATE = (f'sender == "Sandbox" AND (eventMessage CONTAINS "{package.EXECUTABLE}"'
                     f' OR eventMessage CONTAINS "{package.VOLUME_NAME}")')


class Row(NamedTuple):
    """A row of the gate's table: what was asked, the verdict, and the lines that answer it."""
    name: str
    verdict: str
    evidence: str


def log_lines(text: str) -> list:
    """The updater's log as (seconds, words), one a line it wrote."""
    return [(float(found[1]), found[2]) for found in map(LINE.match, text.splitlines()) if found]


def state_value(state: str, key: str) -> str:
    """The value of KEY in state.txt's TEXT, "" when it has none."""
    return next((line.partition("=")[2] for line in state.splitlines() if line.startswith(f"{key}=")), "")


def chain(texts: list, *starts: str) -> list | None:
    """The first line holding each of STARTS, each after the one before it, or None when one is missing."""
    found, at = [], 0
    for wanted in starts:
        at = next((index for index in range(at, len(texts)) if wanted in texts[index]), None)
        if at is None:
            return None
        found.append(texts[at])
        at += 1
    return found


def chain_row(name: str, texts: list, *starts: str) -> Row:
    found = chain(texts, *starts)
    if found is None:
        missing = next(wanted for count, wanted in enumerate(starts, 1) if chain(texts, *starts[:count]) is None)
        return Row(name, NOT_MET, f"no line, in this order, holding: {missing}")
    return Row(name, MET, " | ".join(found))


def path_row(state: str, programs: list) -> Row:
    """The log names no path of the game's own: its state does (moved_from), and so does the process
    list that `start` sampled."""
    moved_from = state_value(state, "moved_from")
    said = [f"state.txt moved_from={moved_from}"] if moved_from else []
    said += [f"process seen: {program}" for program in programs]
    if not said:
        return Row("own path", UNREAD, "no state.txt and no process was seen")
    paths = [moved_from, *programs]
    return Row("own path", MET if any(TRANSLOCATION in path for path in paths) else NOT_MET, " | ".join(said))


def pop_up_row(texts: list, apps: str) -> Row:
    told = [text for text in texts if TOLD in text]
    once = len(told) == 1 and f"{TOLD}{apps}/" in told[0]
    return Row("pop-up", MET if once else NOT_MET,
               " | ".join(told) if told else f"no line holding: {TOLD.strip()}")


def moved_from_row(state: str) -> Row:
    moved_from = state_value(state, "moved_from")
    return Row("moved_from", MET if TRANSLOCATION in moved_from else NOT_MET,
               f"state.txt moved_from={moved_from}" if moved_from else "state.txt names no moved_from")


def again_row(lines: list, apps: str, again_at: float | None) -> Row:
    name = "opened again"
    if again_at is None:
        return Row(name, UNREAD, "`start --again` was not run")
    after = [text for at, text in lines if at >= int(again_at)]
    started = [text for text in after if f"starting {apps}/" in text]
    told = [text for text in after if TOLD in text]
    if not started and (waited := [text for text in after if NOT_DUE in text]):
        return Row(name, UNREAD, f"{waited[0]}: the copy did not look for the placed app (`start --again --due`)")
    evidence = " | ".join(started + told) or f"no line holding: starting {apps}/"
    return Row(name, MET if started and not told else NOT_MET, f"{evidence} (whether macOS asked: the owner)")


def time_row(texts: list) -> Row:
    found = [text for text in texts if SIGNATURE_TIME.search(text)]
    if not found:
        return Row("signature time", UNREAD, "the log gives none")
    return Row("signature time", MET, " | ".join(found))


def log_rows(lines: list, state: str, programs: list, apps: str, again_at: float | None = None) -> list:
    """The rows that the game's own files answer, then the one only a person can. APPS is the one folder
    the move may use, PROGRAMS the paths of the processes seen, AGAIN_AT when the second start was made."""
    texts = [text for _, text in lines]
    return [
        path_row(state, programs),
        chain_row("taken for", texts, "this copy cannot replace itself", f"moving to {apps}/"),
        chain_row("move", texts, f"placed build 200 at {apps}/", f"starting {apps}/",
                  "start 1 of build 200 after its install", CONFIRMED),
        pop_up_row(texts, apps),
        moved_from_row(state),
        again_row(lines, apps, again_at),
        time_row(texts),
        Row("macOS's questions", OWNER,
            "Gatekeeper's one question and nothing after the restart; the pop-up's words, gone by itself;"
            " a key and a controller button answered on the title screen"),
    ]


def about_game(text: str, since: str) -> list:
    """The entries of `log show`'s TEXT from SINCE on that are about the game's identifier: they name it,
    its processes sent them, or they share a msgID with one that does. The installed game has the same
    identifier, so it must not run during the sitting."""
    entries: list[str] = []
    for line in text.splitlines():
        if installed.ENTRY.match(line):
            entries.append(line)
        elif entries:
            entries[-1] += f"\n{line}"
    entries = [entry for entry in entries if entry >= since]
    named = [entry for entry in entries if package.IDENTIFIER in entry]
    processes = {pid for entry in named for pid in PROCESS.findall(entry)}
    named += [entry for entry in entries if processes.intersection(installed.SENDER.findall(entry))]
    messages = {message for entry in named for message in installed.MESSAGE.findall(entry)}
    return [entry for entry in entries if entry in named or messages.intersection(installed.MESSAGE.findall(entry))]


def answers(about: list) -> list:
    """Each service asked for, with the answers logged for its request."""
    asked: dict[str, str] = {}
    given: dict[str, list] = {}
    for entry in about:
        message = installed.MESSAGE.search(entry)
        key = message[0] if message else entry
        if found := SERVICE.search(entry):
            asked[key] = found[1]
        if "AUTHREQ_RESULT" in entry and (found := ANSWER.search(entry)):
            given.setdefault(key, []).append(f"authValue={found[1]}")
    return sorted({f"{service}: {', '.join(given.get(key, [])) or 'no answer logged'}"
                   for key, service in asked.items()})


def system_row(tcc: str, sandbox: str, since: str, execv: str) -> Row:
    """What `log show` gave for the privacy system and the kernel's Sandbox since SINCE, both as local
    "YYYY-MM-DD HH:MM:SS", with the entries from EXECV on counted apart."""
    about = about_game(tcc, since)
    kernel = [entry for entry in sandbox.splitlines() if installed.ENTRY.match(entry) and entry >= since]
    if not about and not kernel:
        return Row("system log", UNREAD, "no entry about the game: nothing is shown either way")
    against = [entry for entry in about if REFUSED.search(entry)] + [entry for entry in kernel if DENIED.search(entry)]
    after = sum(entry >= execv for entry in about + kernel)
    said = (f"{len(about)} privacy entries and {len(kernel)} Sandbox entries, {after} of them after the execv;"
            f" services: {'; '.join(answers(about)) or 'none asked for'};"
            f" refusals or questions: {' | '.join(against) if against else 'none'}")
    return Row("system log", NOT_MET if against else MET, said)
