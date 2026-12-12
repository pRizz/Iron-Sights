"""Write the download buttons for one release's notes (FORK-124).

    python3 release_buttons.py TAG COMMIT OWNER/REPO > buttons.md

windows-release.yml puts the result at the top of each release's notes. The
buttons are the README's SVGs from .github/readme, drawn by make_brand_art.py.
A release's notes cannot use the README's relative paths, so each image is
fetched from raw.githubusercontent.com at the release's own commit, and each
button downloads that release's file, not the newest one: an older release
keeps offering its own build. The browser button is the exception, since the
Pages site always runs the newest build; the line under the buttons says so.
Apple TV has no download: a builder makes it on their own Mac, so its button
opens the builder's guide (scripts/port/tvos.md) at the release's commit.
Standard library only: the release job runs it without the art's packages.
"""
import sys

# Image stem, what it opens, alt text. The target is a file the release uploads,
# BROWSER for the Pages site, or GUIDE for the Apple TV builder's guide.
BUTTONS = (
    ("windows", "Iron-Sights-windows-x86.zip", "Download for Windows"),
    ("macos", "Iron-Sights-macos-arm64.dmg", "Download for macOS (Apple Silicon)"),
    ("linux", "Iron-Sights-linux-x86_64.AppImage", "Download for Linux (x86_64 AppImage)"),
    ("steamdeck", "Iron-Sights-steamdeck-i686.zip", "Download for Steam Deck"),
    ("browser", "browser", "Play the newest build in your browser"),
    ("appletv", "guide", "Apple TV: build it yourself, on a Mac with Xcode and an Apple developer account (guide)"),
)
BREAK_AFTER = "linux"
BROWSER = "browser"
GUIDE = "guide"
GUIDE_PATH = "scripts/port/tvos.md"
PAGES = "https://prizz.github.io/Iron-Sights/"
CREDIT = (
    "Windows is a trademark of the Microsoft group of companies. macOS, Apple TV and the"
    " Apple logo are trademarks of Apple Inc. Steam and Steam Deck are trademarks of Valve"
    " Corporation. Linux® is the registered trademark of Linus Torvalds. Tux is by Larry Ewing, made with"
    " The GIMP. Iron Sights is not affiliated with or endorsed by any of them. Logos from"
    " Simple Icons and Bootstrap Icons."
)


def button(stem, target, alt, tag, commit, repository):
    image = f"https://raw.githubusercontent.com/{repository}/{commit}/.github/readme/{stem}.svg"
    tag_html = f'<img src="{image}" width="260" alt="{alt}" title="{alt}">'
    if target == BROWSER:
        href = PAGES
    elif target == GUIDE:
        href = f"https://github.com/{repository}/blob/{commit}/{GUIDE_PATH}"
    else:
        href = f"https://github.com/{repository}/releases/download/{tag}/{target}"
    return f'  <a href="{href}">{tag_html}</a>'


def notes(tag, commit, repository):
    lines = ['<p align="center">']
    for stem, target, alt in BUTTONS:
        lines.append(button(stem, target, alt, tag, commit, repository))
        if stem == BREAK_AFTER:
            lines.append("  <br>")
    lines.append("</p>")
    lines.append("")
    lines.append('<p align="center">The download buttons fetch this build; the Browser button always plays'
                 " the newest one. Every package, with its checksums, is under Assets below.</p>")
    lines.append("")
    lines.append(f"<sub>{CREDIT}</sub>")
    return "\n".join(lines) + "\n"


def main(argv):
    if len(argv) != 4:
        sys.exit("usage: release_buttons.py TAG COMMIT OWNER/REPO")
    _, tag, commit, repository = argv
    sys.stdout.buffer.write(notes(tag, commit, repository).encode("utf-8"))


if __name__ == "__main__":
    main(sys.argv)
