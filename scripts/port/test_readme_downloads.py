"""The README's download links name files the release really publishes.

The Download section's buttons link to releases/latest/download/<file>, which
GitHub serves only while the newest release has a file of that name. This
checks every such link against the files windows-release.yml uploads with
`gh release create`, that every player package is offered somewhere in the
README, and that the button images exist and come from make_brand_art.py.
Standard library only. CI runs it through test_steam_art.py, which imports
its test case, so the release workflow (a gallery render input) needs no step.
"""
from pathlib import Path
import re
import unittest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
README = ROOT / "README.md"
WORKFLOW = ROOT / ".github/workflows/windows-release.yml"
CHECKSUMS = HERE / "brand-art.sha256"
LATEST = "https://github.com/pRizz/Iron-Sights/releases/latest/download/"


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
        self.assertEqual(released - linked_files(readme()), set(), "README does not offer these packages")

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

    def test_coming_soon_button_has_no_link(self):
        # Apple TV has no package yet: its button must not lead to a missing download.
        text = readme()
        tag = re.search(r'<img src="\.github/readme/appletv\.svg"[^>]*>', text)
        self.assertIsNotNone(tag)
        before = text[:tag.start()]
        self.assertGreater(before.rfind("</a>"), before.rfind("<a "))


if __name__ == "__main__":
    unittest.main()
