"""The README's download links name files the release really publishes.

The Download section's buttons link to releases/latest/download/<file>, which
GitHub serves only while the newest release has a file of that name. This
checks every such link against the files windows-release.yml uploads with
`gh release create`, that every player package is offered somewhere in the
README (the Mac's update archive, which only the game's own updater is to
fetch, is exempted by name in UPDATER_ONLY), and that the button images
exist and come from make_brand_art.py.
It checks release_buttons.py the same way: the buttons at the top of each
release's notes name files that release uploads, at its own tag and commit.
Standard library only. CI runs it through test_steam_art.py, which imports
its test case, so the release workflow needs no step.
"""
from pathlib import Path
import re
import unittest

import release_buttons

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
README = ROOT / "README.md"
WORKFLOW = ROOT / ".github/workflows/windows-release.yml"
CHECKSUMS = HERE / "brand-art.sha256"
LATEST = "https://github.com/pRizz/Iron-Sights/releases/latest/download/"
# Released for the game's own updater to fetch, so the README offers players no link to them.
UPDATER_ONLY = {"Iron-Sights-macos-arm64-update.tar.gz"}


def readme():
    return README.read_text(encoding="utf-8")


def linked_files(text):
    return set(re.findall(re.escape(LATEST) + r"([\w.-]+)", text))


def released_files(workflow):
    line = next(line for line in workflow.splitlines() if "gh release create" in line)
    return set(re.findall(r"\bdist/([\w.-]+)", line))


def player_packages(files):
    return {name for name in files if name.startswith("Iron-Sights-")}


def button_images(text):
    return re.findall(r'<img src="(\.github/readme/[\w.-]+\.svg)"', text)


class ReadmeDownloads(unittest.TestCase):
    def test_parses_links_and_release_files(self):
        self.assertEqual(linked_files(f"[a]({LATEST}Iron-Sights-x.zip) {LATEST}b.dmg"),
                         {"Iron-Sights-x.zip", "b.dmg"})
        workflow = "x\n  gh release create t dist/A.zip dist/SHA.txt --notes-file n\n"
        self.assertEqual(released_files(workflow), {"A.zip", "SHA.txt"})
        self.assertEqual(player_packages({"Iron-Sights-a.zip", "build-info.json"}), {"Iron-Sights-a.zip"})

    def test_every_link_names_a_released_file(self):
        missing = linked_files(readme()) - released_files(WORKFLOW.read_text(encoding="utf-8"))
        self.assertEqual(missing, set(), "README links to files the release does not publish")

    def test_every_player_package_is_offered(self):
        released = player_packages(released_files(WORKFLOW.read_text(encoding="utf-8")))
        self.assertGreater(len(released), 0)
        self.assertEqual(released - UPDATER_ONLY - linked_files(readme()), set(),
                         "README does not offer these packages")

    def test_updater_only_files_are_still_released(self):
        released = released_files(WORKFLOW.read_text(encoding="utf-8"))
        self.assertEqual(UPDATER_ONLY - released, set(), "an exempt file is no longer released")

    def test_buttons_exist_and_come_from_the_generator(self):
        recorded = {line.split("  ", 1)[1] for line in CHECKSUMS.read_text(encoding="utf-8").splitlines()}
        images = button_images(readme())
        self.assertGreaterEqual(len(images), 6)
        for image in images:
            with self.subTest(image=image):
                self.assertTrue((ROOT / image).is_file())
                self.assertIn(image, recorded)

    def test_logos_are_credited_to_their_owners(self):
        text = readme()
        for owner in ("Microsoft", "Apple Inc.", "Valve Corporation", "Linus Torvalds",
                      "not affiliated with or endorsed by"):
            with self.subTest(owner=owner):
                self.assertIn(owner, text)

    def test_apple_tv_button_opens_the_guide(self):
        # Apple TV has no download: a builder makes it, so its button opens the builder's guide.
        text = readme()
        self.assertRegex(text, r'<a href="scripts/port/tvos\.md"><img src="\.github/readme/appletv\.svg"')


    def test_buttons_show_what_they_do(self):
        # A download tray on the buttons that fetch a file, an arrow out of a box
        # (Bootstrap's only even-odd drawing here) on those that open a page: the browser's
        # and Apple TV's, which opens the builder's guide.
        def svg(stem):
            return (ROOT / f".github/readme/{stem}.svg").read_text(encoding="utf-8")

        for stem in ("windows", "macos", "linux", "steamdeck"):
            with self.subTest(stem=stem):
                self.assertIn("Cue: Bootstrap Icons", svg(stem))
                self.assertNotIn('fill-rule="evenodd"', svg(stem))
        for stem in ("browser", "appletv"):
            with self.subTest(stem=stem):
                self.assertIn("Cue: Bootstrap Icons", svg(stem))
                self.assertIn('fill-rule="evenodd"', svg(stem))

    def test_release_buttons_name_released_files(self):
        released = released_files(WORKFLOW.read_text(encoding="utf-8"))
        files = {target for _, target, _ in release_buttons.BUTTONS
                 if target not in (release_buttons.BROWSER, release_buttons.GUIDE)}
        self.assertEqual(files - released, set(), "release notes link to files the release does not publish")
        self.assertEqual(files, linked_files(readme()) & files, "release buttons differ from the README's")

    def test_release_buttons_use_the_release_tag_and_commit(self):
        text = release_buttons.notes("build-9.1-0123456789ab", "0123456789abcdef", "o/r")
        links = re.findall(r'<a href="([^"]+)">', text)
        images = re.findall(r'<img src="([^"]+)"', text)
        self.assertEqual(len(images), len(release_buttons.BUTTONS))
        for image in images:
            self.assertTrue(image.startswith("https://raw.githubusercontent.com/o/r/0123456789abcdef/.github/readme/"))
            self.assertIn(image.split("0123456789abcdef/", 1)[1], CHECKSUMS.read_text(encoding="utf-8"))
        guide = "https://github.com/o/r/blob/0123456789abcdef/scripts/port/tvos.md"
        downloads = [link for link in links if link not in (release_buttons.PAGES, guide)]
        self.assertEqual(len(downloads), 4)
        for link in downloads:
            self.assertTrue(link.startswith("https://github.com/o/r/releases/download/build-9.1-0123456789ab/"))
        self.assertIn(release_buttons.PAGES, links)
        self.assertIn(guide, links)
        self.assertIn("always plays the newest one", text)

    def test_release_apple_tv_button_opens_the_guide_at_the_release_commit(self):
        text = release_buttons.notes("t", "c0ffee", "o/r")
        self.assertRegex(text, r'<a href="https://github\.com/o/r/blob/c0ffee/scripts/port/tvos\.md">'
                               r'<img src="[^"]*appletv\.svg"')

    def test_release_logos_are_credited(self):
        text = release_buttons.notes("t", "c", "o/r")
        for owner in ("Microsoft", "Apple Inc.", "Valve Corporation", "Linus Torvalds",
                      "not affiliated with or endorsed by"):
            with self.subTest(owner=owner):
                self.assertIn(owner, text)

    def test_release_workflow_puts_the_buttons_first(self):
        workflow = WORKFLOW.read_text(encoding="utf-8")
        self.assertIn('scripts/port/release_buttons.py "$tag" "$GITHUB_SHA" "$GITHUB_REPOSITORY" > buttons.md', workflow)
        self.assertIn('write_text(f"{buttons}\\n{news}', workflow)


if __name__ == "__main__":
    unittest.main()
