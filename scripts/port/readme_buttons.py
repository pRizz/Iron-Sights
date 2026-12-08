"""Draw the README's download buttons as SVG (FORK-124). Called by make_brand_art.py.

Each button is a flat GitHub-green rounded rectangle holding the platform's
logo in white, its name and a detail line. The text is Inter, turned into
outlines here, because an SVG shown through an <img> tag cannot load a font.
The logos are copied path for path from pinned releases of two icon packs:

    Simple Icons 16.40.0 (CC0 1.0)      Apple, Tux, Steam Deck, Apple TV
    Bootstrap Icons 1.13.2 (MIT)        Windows, the play button

The packs' licences cover their drawings only. The logos are trademarks of
their owners; README.md credits each one under the buttons.
"""
import re

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

FONT_COMMIT = "d50a0d29b8b01a0a5d2cc7f6fd0fee1fbdbe4ce5"  # the same Google Fonts commit as Black Ops One
INTER_URL = f"https://raw.githubusercontent.com/google/fonts/{FONT_COMMIT}/ofl/inter/Inter%5Bslnt,wght%5D.ttf"
INTER_SHA256 = "bfff5663c84b220f3c6dbb0e5225c66eab3d79e0d67351bbac151b5109c78a2d"
SIMPLE_ICONS = "https://raw.githubusercontent.com/simple-icons/simple-icons/16.40.0/icons/"
BOOTSTRAP_ICONS = "https://raw.githubusercontent.com/twbs/icons/v1.13.2/icons/"
# File, URL, SHA-256, credit written into the SVG beside the path.
LOGOS = {
    "windows": (BOOTSTRAP_ICONS + "windows.svg",
                "c4cf2603cd6da6aec247a7be848c4bba04e786fa8a6f7ff88127149679e8612b",
                "Bootstrap Icons 1.13.2 (MIT, Copyright (c) 2019-2024 The Bootstrap Authors)"),
    "apple": (SIMPLE_ICONS + "apple.svg",
              "2a1509dccd25e6d2bc7a11a8e52941077e1a48555e192ce638699b9f083c2a7c", "Simple Icons 16.40.0 (CC0 1.0)"),
    "linux": (SIMPLE_ICONS + "linux.svg",
              "7e55f2779ae11a83c9dad2d0414a65d8ca7867d0716ce58bfe41ed299ae1447f", "Simple Icons 16.40.0 (CC0 1.0)"),
    "steamdeck": (SIMPLE_ICONS + "steamdeck.svg",
                  "3596016f18dd66d5f54a73eba3ded38e5150426d8822db1cd7e17ddd78131abd", "Simple Icons 16.40.0 (CC0 1.0)"),
    "appletv": (SIMPLE_ICONS + "appletv.svg",
                "49b3f33707b7487f43dbaa0bcc364a0a57fc4dd46caa575b580220323b152ea7", "Simple Icons 16.40.0 (CC0 1.0)"),
    "play": (BOOTSTRAP_ICONS + "play-circle-fill.svg",
             "428b2b1d3b1736a8048d76d1d1b2a8a6e7cbee25e6acf1e7bd17079fe32cc3e8",
             "Bootstrap Icons 1.13.2 (MIT, Copyright (c) 2019-2024 The Bootstrap Authors)"),
}
# File stem, platform, detail line, logo, available. README.md links each available button.
BUTTONS = (
    ("windows", "Windows", "Windows 10/11 · ZIP", "windows", True),
    ("macos", "macOS", "Apple Silicon · DMG", "apple", True),
    ("linux", "Linux", "x86_64 · AppImage", "linux", True),
    ("steamdeck", "Steam Deck", "SteamOS · ZIP", "steamdeck", True),
    ("browser", "Browser", "Play now · No install", "play", True),
    ("appletv", "Apple TV", "Coming soon", "appletv", False),
)
WIDTH, HEIGHT, RADIUS = 260, 70, 12
GREEN = "#1f883d"  # GitHub's primary button green; white text on it reaches 4.5:1
GREY = "#6e7781"   # the unavailable button; white text on it reaches 4.6:1
INK = "#ffffff"
LOGO_BOX = (19, 19, 32)  # left, top, side
TEXT_LEFT = 66
NAME = (600, 22, 33)     # Inter weight, size in px, baseline
DETAIL = (400, 12, 51)


def number(value):
    """Short, fixed formatting, so a rerun writes the same bytes."""
    text = f"{value:.2f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


class Face:
    """One static weight of Inter: glyph outlines, advances and GPOS pair kerning."""

    def __init__(self, path, weight):
        self.font = instantiateVariableFont(TTFont(str(path)), {"wght": weight, "slnt": 0})
        self.glyphs = self.font.getGlyphSet()
        self.cmap = self.font.getBestCmap()
        self.upem = self.font["head"].unitsPerEm
        self.pairs = self.pair_subtables()

    def pair_subtables(self):
        gpos = self.font["GPOS"].table
        indices = sorted({index for record in gpos.FeatureList.FeatureRecord if record.FeatureTag == "kern"
                          for index in record.Feature.LookupListIndex})
        subtables = []
        for index in indices:
            lookup = gpos.LookupList.Lookup[index]
            for subtable in lookup.SubTable:
                if lookup.LookupType == 9:
                    subtable = subtable.ExtSubTable
                if getattr(subtable, "LookupType", lookup.LookupType) == 2:
                    subtables.append(subtable)
        return subtables

    def kern(self, left, right):
        for subtable in self.pairs:
            coverage = subtable.Coverage.glyphs
            if left not in coverage:
                continue
            if subtable.Format == 1:
                pairs = subtable.PairSet[coverage.index(left)].PairValueRecord
                value = next((record.Value1 for record in pairs if record.SecondGlyph == right), None)
            else:
                first = subtable.ClassDef1.classDefs.get(left, 0)
                second = subtable.ClassDef2.classDefs.get(right, 0)
                value = subtable.Class1Record[first].Class2Record[second].Value1
            if value is not None and getattr(value, "XAdvance", 0):
                return value.XAdvance
        return 0

    def outline(self, text, size, left, baseline):
        """The text's outlines as one SVG path, its left edge at left on baseline."""
        scale = size / self.upem
        names = [self.cmap[ord(character)] for character in text]
        pen = SVGPathPen(self.glyphs, ntos=number)
        x = 0
        for index, name in enumerate(names):
            self.glyphs[name].draw(TransformPen(pen, (scale, 0, 0, -scale, left + x * scale, baseline)))
            x += self.glyphs[name].width
            if index + 1 < len(names):
                x += self.kern(name, names[index + 1])
        return pen.getCommands()


def logo_path(svg_text):
    """The single path and the viewBox side of an icon pack's SVG."""
    paths = re.findall(r'<path[^>]* d="([^"]+)"', svg_text)
    if len(paths) != 1:
        raise ValueError("expected one path in a logo, found %d" % len(paths))
    box = [float(value) for value in re.search(r'viewBox="([^"]+)"', svg_text).group(1).split()]
    if box[0] or box[1] or box[2] != box[3]:
        raise ValueError("expected a square viewBox from the origin")
    return paths[0], box[2]


def button_svg(name, detail, logo, credit, available, faces):
    path, side = logo
    left, top, box = LOGO_BOX
    label = f"{name}: {detail}"
    return "\n".join((
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}" '
        f'viewBox="0 0 {WIDTH} {HEIGHT}" role="img" aria-label="{label}">',
        f"<title>{label}</title>",
        "<!-- Drawn by scripts/port/make_brand_art.py. Text: Inter (SIL OFL 1.1) as outlines. "
        f"Logo: {credit}. The logo is a trademark of its owner. -->",
        f'<rect width="{WIDTH}" height="{HEIGHT}" rx="{RADIUS}" fill="{GREEN if available else GREY}"/>',
        f'<path fill="{INK}" transform="translate({left} {top}) scale({number(box / side)})" d="{path}"/>',
        f'<path fill="{INK}" d="{faces[0].outline(name, NAME[1], TEXT_LEFT, NAME[2])}"/>',
        f'<path fill="{INK}" d="{faces[1].outline(detail, DETAIL[1], TEXT_LEFT, DETAIL[2])}"/>',
        "</svg>",
        ""))


def render(output, font_path, download, cache):
    """Write every button into output; download(url, sha256, target) fetches the pinned files."""
    output.mkdir(parents=True, exist_ok=True)
    faces = (Face(font_path, NAME[0]), Face(font_path, DETAIL[0]))
    for stem, name, detail, logo, available in BUTTONS:
        url, digest, credit = LOGOS[logo]
        source = download(url, digest, cache / f"{logo}.svg").read_text(encoding="utf-8")
        target = output / f"{stem}.svg"
        target.write_bytes(button_svg(name, detail, logo_path(source), credit, available, faces).encode("utf-8"))
        print(target)


def outputs(output):
    return [output / f"{row[0]}.svg" for row in BUTTONS]


if __name__ == "__main__":
    raise SystemExit("Run make_brand_art.py, which draws these with the rest of the brand art.")
