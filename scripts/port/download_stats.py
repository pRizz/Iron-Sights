#!/usr/bin/env python3
"""Count the downloads of every release file each night (FORK-145).

GitHub counts each download of a file attached to a release and gives the
running total through its public API. It keeps no history: yesterday's total
is gone once today's replaces it. `.github/workflows/download-stats.yml` runs
this every night to write the totals down, on the `download-stats` branch, so
that the days can be told apart from then on.

    download_stats.py update --data DIR [--repo owner/name] [--date YYYY-MM-DD]
    download_stats.py render --data DIR [--repo owner/name]

DIR is a checkout of the `download-stats` branch. `update` keeps four files
there; `render` redraws the last two from the first two, after a change to
the chart.

    ledger.json    the highest count seen for each file of each release
    history.jsonl  one line a day: the total for each file name
    downloads.svg  the chart the README shows (download_stats_chart.py)
    README.md      the same figures as tables

The ledger is what makes a total safe to publish: it only ever rises. A
release that is deleted, or a file uploaded again under the same name, keeps
the count it was last seen with.

The first run has no earlier night to compare with. It fills the days before
it with an estimate: each release's downloads, placed on the day the release
was published. Those lines say `"source": "release-date"`; a night that was
really counted says `"source": "counted"`. The estimate is written once and
never redrawn from later counts.

Standard library only. With GH_TOKEN or GITHUB_TOKEN set the requests are
authenticated; without one GitHub allows 60 an hour, and a count takes one
request for every 100 releases.
"""
import argparse
import datetime
import json
import os
import sys
import time
import urllib.error
import urllib.request
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import download_stats_chart as chart  # noqa: E402

API = "https://api.github.com"
DEFAULT_REPOSITORY = "pRizz/Iron-Sights"
PAGE_SIZE = 100
ESTIMATED = "release-date"
COUNTED = "counted"

# A game package is a file a player installs, as opposed to the checksums,
# build records and provenance published beside it. Its platform is read from
# its name: key, the name the chart shows, what the file name contains.
PACKAGE_SUFFIXES = (".zip", ".AppImage", ".tar.gz", ".dmg")
PLATFORMS = (
    ("windows", "Windows", "-windows-"),
    ("linux", "Linux", "-linux-"),
    ("steamdeck", "Steam Deck", "-steamdeck-"),
    ("macos", "macOS", "-macos-"),
)


@dataclass(frozen=True)
class Release:
    """One published release: its files' download counts by file name."""
    release_id: str
    tag: str
    published: str  # the UTC day, YYYY-MM-DD
    files: dict


def platform_of(name):
    """The platform key of a game package, or None for any other file."""
    if not name.endswith(PACKAGE_SUFFIXES):
        return None
    for key, _label, marker in PLATFORMS:
        if marker in name:
            return key
    return None


def platform_totals(files):
    """{platform key: downloads} of the game packages among `files`."""
    totals = {key: 0 for key, _label, _marker in PLATFORMS}
    for name, count in files.items():
        maybe_platform = platform_of(name)
        if maybe_platform is not None:
            totals[maybe_platform] += count
    return totals


def parse_release(raw):
    """A Release from the API's record, or None for a draft: a draft's files
    cannot be downloaded, and it has no day to be placed on."""
    maybe_published = raw.get("published_at")
    if raw.get("draft") or not maybe_published:
        return None
    files = {}
    for asset in raw.get("assets") or []:
        name = asset["name"]
        files[name] = files.get(name, 0) + int(asset.get("download_count") or 0)
    return Release(str(raw["id"]), raw["tag_name"], maybe_published[:10], files)


def merge_ledger(ledger, seen):
    """The ledger with tonight's releases added. No count ever falls, and a
    release that is no longer listed keeps its place."""
    merged = dict(ledger)
    for release in seen:
        maybe_known = merged.get(release.release_id)
        files = dict(maybe_known.files) if maybe_known else {}
        for name, count in release.files.items():
            files[name] = max(files.get(name, 0), count)
        published = maybe_known.published if maybe_known else release.published
        merged[release.release_id] = Release(release.release_id, release.tag, published, files)
    return merged


def file_totals(ledger, maybe_until=None):
    """{file name: downloads} over the ledger, or over only the releases
    published on or before the day `maybe_until`."""
    totals = {}
    for release in ledger.values():
        if maybe_until is not None and release.published > maybe_until:
            continue
        for name, count in release.files.items():
            totals[name] = totals.get(name, 0) + count
    return dict(sorted(totals.items()))


def days_between(first, last):
    """Every day from `first` to `last`, both included, as YYYY-MM-DD."""
    day = datetime.date.fromisoformat(first)
    end = datetime.date.fromisoformat(last)
    days = []
    while day <= end:
        days.append(day.isoformat())
        day += datetime.timedelta(days=1)
    return days


def estimate_rows(ledger, before):
    """A line for each day from the first release to the day before `before`,
    giving each release's downloads to the day it was published."""
    if not ledger:
        return []
    first = min(release.published for release in ledger.values())
    last = (datetime.date.fromisoformat(before) - datetime.timedelta(days=1)).isoformat()
    return [{"date": day, "source": ESTIMATED, "files": file_totals(ledger, day)}
            for day in days_between(first, last)]


def record_count(history, ledger, date):
    """The history with `date`'s count in it. An empty history is first filled
    with the estimate; a second run on one day replaces that day's line."""
    rows = list(history) if history else estimate_rows(ledger, date)
    rows = [row for row in rows if row["date"] != date]
    rows.append({"date": date, "source": COUNTED, "files": file_totals(ledger)})
    return sorted(rows, key=lambda row: row["date"])


def chart_rows(history):
    """The history as the chart takes it: each day's game packages by platform."""
    rows = []
    for row in history:
        series = platform_totals(row["files"])
        rows.append({"date": row["date"], "series": series, "total": sum(series.values())})
    return rows


def maybe_counted_from(history):
    """The first day that was really counted, or None when none was."""
    counted = [row["date"] for row in history if row["source"] == COUNTED]
    return min(counted) if counted else None


def draw(history):
    series = tuple((key, label) for key, label, _marker in PLATFORMS)
    return chart.render_svg(chart_rows(history), series, maybe_counted_from(history))


def summary_markdown(history, repository):
    """The branch's README: the chart, and its figures as tables."""
    latest = history[-1]
    platforms = platform_totals(latest["files"])
    lines = [
        "# Iron Sights download counts",
        "",
        f"Counted every night from the files of [{repository}'s releases]"
        f"(https://github.com/{repository}/releases) by `scripts/port/download_stats.py`"
        " on `main`. This branch holds nothing else, and a person never edits it.",
        "",
        "![Downloads of the game's packages over time](downloads.svg)",
        "",
        f"As of {chart.long_date(latest['date'])}:",
        "",
        "| Platform | Downloads |",
        "|---|---:|",
    ]
    for key, label, _marker in PLATFORMS:
        lines.append(f"| {label} | {platforms[key]:,} |")
    lines.append(f"| **All game packages** | **{sum(platforms.values()):,}** |")
    lines += ["", "| File | Downloads |", "|---|---:|"]
    for name, count in sorted(latest["files"].items(), key=lambda item: (-item[1], item[0])):
        lines.append(f"| `{name}` | {count:,} |")
    lines.append(f"| **Every file** | **{sum(latest['files'].values()):,}** |")
    lines += ["", "A download is one fetch of a file, as GitHub counts it: a new player, the game"
              " updating itself, a mirror or a bot all count the same. The browser build is"
              " not a download and is not counted."]
    maybe_first = maybe_counted_from(history)
    if maybe_first is not None and history[0]["source"] == ESTIMATED:
        lines += ["", f"GitHub keeps no history, so the days before {chart.long_date(maybe_first)}"
                  " are an estimate: each build's downloads, placed on the day the build was"
                  " released. From that day on each night's total is the one counted that night."]
    return "\n".join(lines) + "\n"


# --- files ---------------------------------------------------------------

def dump_ledger(ledger):
    """The ledger as JSON with one release a line, so that a night's commit
    changes only the lines of the releases that were downloaded."""
    names = sorted({name for release in ledger.values() for name in release.files})
    rows = []
    for release in sorted(ledger.values(), key=lambda item: (item.published, int(item.release_id))):
        counts = [release.files.get(name, 0) for name in names]
        while counts and counts[-1] == 0:
            counts.pop()
        row = json.dumps([release.tag, release.published, counts], separators=(",", ":"))
        rows.append(f'  "{release.release_id}":{row}')
    head = json.dumps(names, separators=(",", ":"))
    return '{\n "names":' + head + ',\n "releases":{\n' + ",\n".join(rows) + "\n }\n}\n"


def load_ledger(text):
    raw = json.loads(text)
    names = raw["names"]
    ledger = {}
    for release_id, (tag, published, counts) in raw["releases"].items():
        files = {names[index]: count for index, count in enumerate(counts) if count}
        ledger[release_id] = Release(release_id, tag, published, files)
    return ledger


def dump_history(history):
    return "".join(json.dumps(row, separators=(",", ":")) + "\n" for row in history)


def load_history(text):
    return [json.loads(line) for line in text.splitlines() if line.strip()]


def read_data(directory):
    ledger_path, history_path = directory / "ledger.json", directory / "history.jsonl"
    ledger = load_ledger(ledger_path.read_text(encoding="utf-8")) if ledger_path.exists() else {}
    history = load_history(history_path.read_text(encoding="utf-8")) if history_path.exists() else []
    return ledger, history


def write_data(directory, ledger, history, repository):
    directory.mkdir(parents=True, exist_ok=True)
    outputs = {
        "ledger.json": dump_ledger(ledger),
        "history.jsonl": dump_history(history),
        "downloads.svg": draw(history),
        "README.md": summary_markdown(history, repository),
    }
    for name, text in outputs.items():
        (directory / name).write_bytes(text.encode("utf-8"))


# --- GitHub --------------------------------------------------------------

def http_get_json(url, maybe_token, attempts=3, sleep=time.sleep):
    headers = {"Accept": "application/vnd.github+json", "X-GitHub-Api-Version": "2022-11-28",
               "User-Agent": "download-stats"}
    if maybe_token:
        headers["Authorization"] = f"Bearer {maybe_token}"
    for attempt in range(1, attempts + 1):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=headers), timeout=60) as reply:
                return json.load(reply)
        except urllib.error.HTTPError as error:
            # A refusal (no such repository, rate limit) will not pass on a second try.
            if error.code < 500 or attempt == attempts:
                raise
        except (urllib.error.URLError, TimeoutError):
            if attempt == attempts:
                raise
        sleep(10 * attempt)
    raise AssertionError("unreachable")


def fetch_releases(repository, maybe_token, get=http_get_json):
    """Every published release of `repository`, a page at a time."""
    releases, page = [], 1
    while True:
        batch = get(f"{API}/repos/{repository}/releases?per_page={PAGE_SIZE}&page={page}", maybe_token)
        releases += [release for release in map(parse_release, batch) if release is not None]
        if len(batch) < PAGE_SIZE:
            return releases
        page += 1


# --- commands ------------------------------------------------------------

def update(directory, repository, date, maybe_token):
    ledger, history = read_data(directory)
    seen = fetch_releases(repository, maybe_token)
    if not seen and not ledger:
        sys.exit(f"download_stats: {repository} has no published release to count")
    ledger = merge_ledger(ledger, seen)
    first_run = not history
    history = record_count(history, ledger, date)
    write_data(directory, ledger, history, repository)
    platforms = platform_totals(history[-1]["files"])
    print(f"download_stats: {len(seen)} releases listed, {len(ledger)} in the ledger")
    if first_run:
        print(f"download_stats: first run; {len(history) - 1} earlier days estimated by release date")
    print(f"download_stats: {date}: {sum(platforms.values()):,} game packages "
          f"({', '.join(f'{key} {count:,}' for key, count in platforms.items())}); "
          f"{sum(history[-1]['files'].values()):,} downloads of every file")


def render(directory, repository):
    ledger, history = read_data(directory)
    if not history:
        sys.exit(f"download_stats: {directory} has no history.jsonl to draw")
    write_data(directory, ledger, history, repository)
    print(f"download_stats: redrew {directory / 'downloads.svg'} from {len(history)} days")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("update", "render"):
        command = commands.add_parser(name)
        command.add_argument("--data", type=Path, required=True,
                             help="a checkout of the download-stats branch")
        command.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY") or DEFAULT_REPOSITORY)
    commands.choices["update"].add_argument(
        "--date", default=datetime.datetime.now(datetime.timezone.utc).date().isoformat(),
        help="the day to record the count under (default: today, UTC)")
    args = parser.parse_args(argv)
    if args.command == "render":
        render(args.data, args.repo)
        return
    datetime.date.fromisoformat(args.date)
    update(args.data, args.repo, args.date, os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN"))


if __name__ == "__main__":
    main()
