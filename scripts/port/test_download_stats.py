#!/usr/bin/env python3
"""Checks for download_stats.py and its chart (FORK-145). No network: the
release records are the shape GitHub's API gives."""
import re
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import download_stats as stats  # noqa: E402
import download_stats_chart as chart  # noqa: E402

ROOT = HERE.parents[1]
RELEASE_WORKFLOW = ROOT / ".github/workflows/windows-release.yml"
COUNT_WORKFLOW = ROOT / ".github/workflows/download-stats.yml"
SERIES = tuple((key, label) for key, label, _marker in stats.PLATFORMS)


def api_release(release_id, day, files, draft=False):
    return {"id": release_id, "tag_name": f"build-{release_id}", "draft": draft,
            "published_at": None if draft else f"{day}T06:43:43Z",
            "assets": [{"name": name, "download_count": count} for name, count in files.items()]}


def release(release_id, day, files):
    return stats.parse_release(api_release(release_id, day, files))


def ledger_of(*releases):
    return stats.merge_ledger({}, releases)


def rows(*totals, start_day=1):
    """Chart rows on consecutive December days, all downloads on Windows."""
    return [{"date": f"2026-12-{start_day + index:02d}", "total": total,
             "series": {"windows": total, "linux": 0, "steamdeck": 0, "macos": 0}}
            for index, total in enumerate(totals)]


class Platforms(unittest.TestCase):
    def test_a_package_has_the_platform_in_its_name(self):
        self.assertEqual(stats.platform_of("Iron-Sights-windows-x64.zip"), "windows")
        self.assertEqual(stats.platform_of("Project-Midas-ADS-windows-x86.zip"), "windows")
        self.assertEqual(stats.platform_of("Iron-Sights-linux-x86_64.AppImage"), "linux")
        self.assertEqual(stats.platform_of("Iron-Sights-linux-i686.tar.gz"), "linux")
        self.assertEqual(stats.platform_of("Iron-Sights-steamdeck-i686.zip"), "steamdeck")
        self.assertEqual(stats.platform_of("Iron-Sights-macos-arm64.dmg"), "macos")

    def test_the_macs_update_archive_counts_as_a_mac_download(self):
        self.assertEqual(stats.platform_of("Iron-Sights-macos-arm64-update.tar.gz"), "macos")

    def test_checksums_and_build_records_are_not_packages(self):
        for name in ("SHA256SUMS-linux.txt", "windows-x64-build-info.json", "linux-build-inputs.json",
                     "build-provenance.sigstore.json", "SHA256SUMS-macos-arm64.txt"):
            self.assertIsNone(stats.platform_of(name), name)

    def test_every_package_the_release_uploads_is_counted_under_a_platform(self):
        # Arrange: the files `gh release create` is given, as test_readme_downloads.py reads them
        create = re.search(r"gh release create .*", RELEASE_WORKFLOW.read_text(encoding="utf-8")).group(0)
        uploaded = re.findall(r"dist/(\S+)", create)
        packages = [name for name in uploaded if name.endswith(stats.PACKAGE_SUFFIXES)]

        # Act
        uncounted = [name for name in packages if stats.platform_of(name) is None]

        # Assert: a new platform's package needs a row in PLATFORMS
        self.assertGreaterEqual(len(packages), 9)
        self.assertEqual(uncounted, [])

    def test_platform_totals_leave_other_files_out(self):
        totals = stats.platform_totals({"Iron-Sights-windows-x86.zip": 5, "Iron-Sights-windows-x64.zip": 7,
                                        "SHA256SUMS.txt": 100, "Iron-Sights-macos-arm64.dmg": 2})
        self.assertEqual(totals, {"windows": 12, "linux": 0, "steamdeck": 0, "macos": 2})


class Ledger(unittest.TestCase):
    def test_a_draft_is_not_a_release(self):
        self.assertIsNone(stats.parse_release(api_release(1, "2026-12-01", {"a.zip": 3}, draft=True)))

    def test_a_release_is_read_by_its_utc_day(self):
        parsed = release(7, "2026-12-01", {"a.zip": 3})
        self.assertEqual((parsed.release_id, parsed.tag, parsed.published, parsed.files),
                         ("7", "build-7", "2026-12-01", {"a.zip": 3}))

    def test_a_deleted_release_keeps_its_count(self):
        # Arrange
        ledger = ledger_of(release(1, "2026-12-01", {"a.zip": 40}), release(2, "2026-12-02", {"a.zip": 5}))

        # Act: the second night lists only release 2
        ledger = stats.merge_ledger(ledger, [release(2, "2026-12-02", {"a.zip": 9})])

        # Assert
        self.assertEqual(stats.file_totals(ledger), {"a.zip": 49})

    def test_a_count_never_falls(self):
        # Arrange
        ledger = ledger_of(release(1, "2026-12-01", {"a.zip": 40, "b.txt": 2}))

        # Act: the file was uploaded again and its count began from nothing
        ledger = stats.merge_ledger(ledger, [release(1, "2026-12-01", {"a.zip": 3, "b.txt": 6})])

        # Assert
        self.assertEqual(ledger["1"].files, {"a.zip": 40, "b.txt": 6})

    def test_the_ledger_file_reads_back_the_same(self):
        ledger = ledger_of(release(1, "2026-12-01", {"a.zip": 40, "z.txt": 0}),
                           release(2, "2026-12-02", {"b.dmg": 5, "z.txt": 1}))
        text = stats.dump_ledger(ledger)
        self.assertEqual(stats.file_totals(stats.load_ledger(text)), {"a.zip": 40, "b.dmg": 5, "z.txt": 1})
        self.assertEqual(stats.dump_ledger(stats.load_ledger(text)), text)

    def test_the_ledger_file_has_a_line_for_each_release(self):
        ledger = ledger_of(release(1, "2026-12-01", {"a.zip": 40}), release(2, "2026-12-02", {"a.zip": 5}))
        lines = stats.dump_ledger(ledger).splitlines()
        self.assertEqual([line for line in lines if "build-" in line],
                         ['  "1":["build-1","2026-12-01",[40]],', '  "2":["build-2","2026-12-02",[5]]'])


class History(unittest.TestCase):
    def setUp(self):
        self.ledger = ledger_of(release(1, "2026-12-01", {"a.zip": 10}),
                                release(2, "2026-12-03", {"a.zip": 4, "b.txt": 1}))

    def test_the_first_run_estimates_the_days_before_it_by_release_date(self):
        # Act
        history = stats.record_count([], self.ledger, "2026-12-05")

        # Assert: a line a day, each release's downloads from the day it was published
        self.assertEqual([(row["date"], row["source"], row["files"]) for row in history], [
            ("2026-12-01", "release-date", {"a.zip": 10}),
            ("2026-12-02", "release-date", {"a.zip": 10}),
            ("2026-12-03", "release-date", {"a.zip": 14, "b.txt": 1}),
            ("2026-12-04", "release-date", {"a.zip": 14, "b.txt": 1}),
            ("2026-12-05", "counted", {"a.zip": 14, "b.txt": 1}),
        ])

    def test_a_later_night_adds_one_line_and_leaves_the_estimate_alone(self):
        # Arrange
        history = stats.record_count([], self.ledger, "2026-12-05")
        ledger = stats.merge_ledger(self.ledger, [release(1, "2026-12-01", {"a.zip": 30})])

        # Act
        later = stats.record_count(history, ledger, "2026-12-06")

        # Assert
        self.assertEqual(later[:-1], history)
        self.assertEqual(later[-1], {"date": "2026-12-06", "source": "counted", "files": {"a.zip": 34, "b.txt": 1}})

    def test_a_second_run_on_one_day_replaces_that_days_line(self):
        history = stats.record_count([], self.ledger, "2026-12-05")
        ledger = stats.merge_ledger(self.ledger, [release(2, "2026-12-03", {"a.zip": 6})])
        again = stats.record_count(history, ledger, "2026-12-05")
        self.assertEqual(len(again), len(history))
        self.assertEqual(again[-1]["files"], {"a.zip": 16, "b.txt": 1})

    def test_the_history_file_reads_back_the_same(self):
        history = stats.record_count([], self.ledger, "2026-12-05")
        self.assertEqual(stats.load_history(stats.dump_history(history)), history)

    def test_the_first_counted_day(self):
        history = stats.record_count([], self.ledger, "2026-12-05")
        self.assertEqual(stats.maybe_counted_from(history), "2026-12-05")
        self.assertIsNone(stats.maybe_counted_from(history[:-1]))


class Fetch(unittest.TestCase):
    def test_pages_are_read_until_a_short_one(self):
        # Arrange: 100 releases, then 3 with a draft among them
        pages = {1: [api_release(n, "2026-12-01", {"a.zip": 1}) for n in range(100)],
                 2: [api_release(200, "2026-12-02", {"a.zip": 1}), api_release(201, "2026-12-02", {}, draft=True),
                     api_release(202, "2026-12-02", {"a.zip": 1})]}
        asked = []

        def get(url, maybe_token):
            asked.append((url, maybe_token))
            return pages[int(url.rsplit("=", 1)[1])]

        # Act
        releases = stats.fetch_releases("owner/name", "token", get=get)

        # Assert
        self.assertEqual(len(releases), 102)
        self.assertEqual(asked, [("https://api.github.com/repos/owner/name/releases?per_page=100&page=1", "token"),
                                 ("https://api.github.com/repos/owner/name/releases?per_page=100&page=2", "token")])


class Files(unittest.TestCase):
    def test_the_four_files_are_written_and_the_tables_give_the_totals(self):
        # Arrange
        ledger = ledger_of(release(1, "2026-12-01", {"Iron-Sights-windows-x64.zip": 1200, "SHA256SUMS.txt": 30}),
                           release(2, "2026-12-03", {"Iron-Sights-macos-arm64.dmg": 45}))
        history = stats.record_count([], ledger, "2026-12-05")

        # Act
        with tempfile.TemporaryDirectory() as folder:
            stats.write_data(Path(folder), ledger, history, "owner/name")
            written = {path.name: path.read_bytes() for path in Path(folder).iterdir()}
            read_ledger, read_history = stats.read_data(Path(folder))

        # Assert
        self.assertEqual(sorted(written), ["README.md", "downloads.svg", "history.jsonl", "ledger.json"])
        self.assertEqual((read_ledger, read_history), (ledger, history))
        summary = written["README.md"].decode("utf-8")
        self.assertIn("| Windows | 1,200 |", summary)
        self.assertIn("| **All game packages** | **1,245** |", summary)
        self.assertIn("| **Every file** | **1,275** |", summary)
        self.assertIn("days before 5 Dec 2026", summary)
        self.assertNotIn(b"\r", written["README.md"] + written["downloads.svg"] + written["ledger.json"])


class Chart(unittest.TestCase):
    def test_axis_values_are_round_and_reach_the_top(self):
        self.assertEqual(chart.nice_ticks(11_582), [0, 2500, 5000, 7500, 10000, 12500])
        self.assertEqual(chart.nice_ticks(340), [0, 100, 200, 300, 400])
        self.assertEqual(chart.nice_ticks(0), [0, 1])
        self.assertEqual(chart.nice_ticks(4), [0, 1, 2, 3, 4])
        for maximum in (1, 7, 99, 1000, 45_678, 2_300_000):
            ticks = chart.nice_ticks(maximum)
            self.assertGreaterEqual(ticks[-1], maximum)
            self.assertLessEqual(len(ticks), 6)

    def test_axis_labels_are_full_under_ten_thousand_and_compact_above(self):
        self.assertEqual([chart.axis_label(value, 4000) for value in (0, 1000, 4000)], ["0", "1,000", "4,000"])
        self.assertEqual([chart.axis_label(value, 12500) for value in (0, 2500, 10000)], ["0", "2.5K", "10K"])
        self.assertEqual(chart.axis_label(1_500_000, 2_000_000), "1.5M")

    def test_months_are_ticked_with_the_year_at_the_first_and_each_january(self):
        self.assertEqual(chart.month_ticks("2026-10-23", "2027-02-10"),
                         [("2026-11-01", "Nov 2026"), ("2026-12-01", "Dec"),
                          ("2027-01-01", "Jan 2027"), ("2027-02-01", "Feb")])

    def test_many_months_are_ticked_a_few_apart(self):
        ticks = chart.month_ticks("2026-10-23", "2029-10-23")
        self.assertEqual([label for _day, label in ticks],
                         ["Jan 2027", "Jul", "Jan 2028", "Jul", "Jan 2029", "Jul"])
        self.assertLessEqual(len(chart.month_ticks("2026-10-23", "2046-10-23")), 8)

    def test_a_span_inside_one_month_is_ticked_at_its_ends(self):
        self.assertEqual(chart.month_ticks("2026-12-02", "2026-12-20"),
                         [("2026-12-02", "2 Dec 2026"), ("2026-12-20", "20 Dec 2026")])

    def test_close_labels_are_moved_apart_in_their_order(self):
        # Act: Windows and Linux end 7 apart; the last two sit under the plot's foot
        placed = chart.spread_labels([300.0, 307.0, 120.0, 391.0, 392.0], 128, 392, gap=18)

        # Assert
        self.assertEqual(placed, [300.0, 318.0, 128.0, 374.0, 392.0])

    def test_a_long_history_is_drawn_from_fewer_points_and_keeps_its_last(self):
        days = list(range(2000))
        kept = chart.thin(days, 600)
        self.assertLessEqual(len(kept), 601)
        self.assertEqual((kept[0], kept[-1]), (0, 1999))

    def test_the_chart_is_well_formed_and_names_each_line_with_its_number(self):
        # Arrange
        days = rows(10, 400, 2600, 11_582)
        days[-1]["series"] = {"windows": 4856, "linux": 4372, "steamdeck": 2014, "macos": 340}

        # Act
        svg = chart.render_svg(days, SERIES, "2026-12-04")
        text = " ".join(ElementTree.fromstring(svg).itertext())

        # Assert
        for label, value in (("Total", "11,582"), ("Windows", "4,856"), ("Linux", "4,372"),
                             ("Steam Deck", "2,014"), ("macOS", "340")):
            self.assertRegex(text, rf"{label}\s*{value}")
        self.assertIn("counted nightly from 4 Dec 2026", text)
        self.assertNotIn("nan", svg.lower())
        self.assertIn("prefers-color-scheme: light", svg)

    def test_one_day_alone_can_be_drawn(self):
        svg = chart.render_svg(rows(12), SERIES, "2026-12-01")
        ElementTree.fromstring(svg)
        self.assertNotIn("counted nightly", svg)

    def test_one_scheme_alone_has_no_other(self):
        svg = chart.render_svg(rows(1, 2), SERIES, None, "light")
        self.assertNotIn("prefers-color-scheme", svg)
        self.assertIn(chart.SERIES_COLOURS["light"][0], svg)
        self.assertNotIn(chart.SERIES_COLOURS["dark"][0], svg)

    def test_the_platforms_fit_the_palette(self):
        self.assertLessEqual(len(stats.PLATFORMS), len(chart.SERIES_COLOURS["dark"]))
        self.assertEqual(len(chart.SERIES_COLOURS["dark"]), len(chart.SERIES_COLOURS["light"]))


class Workflow(unittest.TestCase):
    def test_the_nightly_job_checks_out_both_scripts(self):
        text = COUNT_WORKFLOW.read_text(encoding="utf-8")
        for name in ("scripts/port/download_stats.py", "scripts/port/download_stats_chart.py"):
            self.assertIn(name, text)

    def test_the_readme_shows_the_chart_from_the_branch_the_job_writes(self):
        text = COUNT_WORKFLOW.read_text(encoding="utf-8")
        branch = re.search(r"STATS_BRANCH: (\S+)", text).group(1)
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        self.assertIn(f"https://raw.githubusercontent.com/pRizz/Iron-Sights/{branch}/downloads.svg", readme)
        self.assertIn(f"https://github.com/pRizz/Iron-Sights/tree/{branch}", readme)


if __name__ == "__main__":
    unittest.main()
