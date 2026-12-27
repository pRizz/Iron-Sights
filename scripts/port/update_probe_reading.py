"""How a case of the update probe (update_probe.py, UPD-005) reads what it measured: the probe's answers,
Launch Services' records and the table they are set down in. Nothing here needs a Mac.
"""
import contextlib
from pathlib import Path
import re
import stat
from typing import Iterator, NamedTuple

APP_INFO = re.compile(r'bundle path="(?P<bundle>[^"]*)".*?pid = (?P<pid>\d+).*?type="(?P<type>[^"]*)"'
                      r'.*?Version="(?P<version>[^"]*)"', re.DOTALL)


class Answer(NamedTuple):
    """What the probe said to one command."""
    result: str
    ms: str


# A probe that died partway says so to nobody: its silence is an answer of its own, and a failure.
NO_ANSWER = Answer("no answer", "-")


def answer(lines: list[dict], verb: str, version: str = "1") -> Answer:
    """What VERSION of the probe said to VERB, the first time it is in LINES."""
    return next((Answer(line["result"], line["ms"]) for line in lines
                 if line["verb"] == verb and line["version"] == version), NO_ANSWER)


def accepted(said: Answer) -> bool:
    return said.result == "ok"


def refused(said: Answer) -> bool:
    """The signature check said no: an OSStatus, and not an errno or silence."""
    return said.result.startswith("status:")


class Row(NamedTuple):
    """One thing a case measured. AGREES is None where the design leaves the answer open."""
    what: str
    probe: str
    system: str
    expected: str
    agrees: bool | None


def table(rows: list[Row]) -> str:
    """ROWS as a Markdown table, as FORK-095 keeps them."""
    words = {True: "yes", False: "NO", None: "recorded"}
    lines = ["| What was done | The probe | The system's tools | The design expects | As expected |",
             "|---|---|---|---|---|"]
    lines += [f"| {row.what} | {row.probe} | {row.system} | {row.expected} | {words[row.agrees]} |" for row in rows]
    return "\n".join(lines)


def disagreements(rows: list[Row]) -> list[str]:
    """The rows that went against the design."""
    return [f"{row.what}: the design expects {row.expected}; the probe: {row.probe}; the system: {row.system}"
            for row in rows if row.agrees is False]


class Seen(NamedTuple):
    """How Launch Services knows one process; a Foreground one has a Dock icon."""
    pid: str
    bundle: str
    type: str
    version: str


def app_info(text: str) -> Seen | None:
    """What `lsappinfo info -app PID` says, None when Launch Services does not know the process."""
    match = APP_INFO.search(text)
    return Seen(match["pid"], match["bundle"], match["type"], match["version"]) if match else None


def said_by(lines: list[dict]) -> str:
    """The report's LINES as a table's cell."""
    return ("; ".join(f"version={line['version']} pid={line['pid']} {line['verb']} {line['result']}"
                      for line in lines) or NO_ANSWER.result)


def held_of(seen: list[Seen]) -> str:
    """Launch Services' records SEEN, in order, as a table's cell."""
    return (", then ".join(f"pid {record.pid} {record.type} version {record.version} at {record.bundle}"
                           for record in seen) or "Launch Services held no record")


@contextlib.contextmanager
def read_only(folder: Path) -> Iterator[None]:
    """FOLDER refuses writes meanwhile; its mode comes back whatever happens."""
    mode = stat.S_IMODE(folder.stat().st_mode)
    folder.chmod(0o555)
    try:
        yield
    finally:
        folder.chmod(mode)
