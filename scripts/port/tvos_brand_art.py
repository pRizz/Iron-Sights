"""The Apple TV app's Home screen icon and Top Shelf image, for make_brand_art.py (TV-002 Task 7).

tvOS shows an app's icon as a stack of layers that move apart as the remote's focus tilts it, and
a Top Shelf image above the row when the app sits there. Both come from an asset catalog that
`xcrun actool` compiles into the app (scripts/port/tvos_build.py app). This module writes that
catalog, port/tvos/Assets.xcassets, from the generator's own parts (TV-002 decision 2): the
background gradient, the sight's glow and the sight, as three layers at 400 x 240 (the Home
screen; 800 x 480 for the Apple TV 4K) and 1280 x 768 (the App Store size actool asks for), and
the Top Shelf image as the Steam banner is drawn, at 1920 x 720 and 2320 x 720 (wide), each with
its 2x copy. The icon layers carry no text; the Top Shelf images carry the title.
"""
import json
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "port/tvos/Assets.xcassets"
BRAND = "App Icon & Top Shelf Image.brandassets"
LAYERS = ("Front", "Middle", "Back")
INFO = {"author": "xcode", "version": 1}
# (imagestack, role size, the scales drawn); the App Store stack has its one size.
ICON_STACKS = (("App Icon.imagestack", (400, 240), (1, 2)),
               ("App Icon - App Store.imagestack", (1280, 768), (1,)))
# (imageset, role, role size)
TOP_SHELF = (("Top Shelf Image.imageset", "top-shelf-image", (1920, 720)),
             ("Top Shelf Image Wide.imageset", "top-shelf-image-wide", (2320, 720)))


def brand_contents():
    """The brand assets folder's Contents.json: the icon stacks and the two Top Shelf images."""
    assets = [{"filename": name, "idiom": "tv", "role": "primary-app-icon", "size": f"{w}x{h}"}
              for name, (w, h), _ in ICON_STACKS]
    assets += [{"filename": name, "idiom": "tv", "role": role, "size": f"{w}x{h}"}
               for name, role, (w, h) in TOP_SHELF]
    return {"assets": assets, "info": INFO}


def imageset_contents(stem, scales):
    """An image set's Contents.json naming STEM's PNG at each scale."""
    return {"images": [{"filename": f"{stem}@{scale}x.png", "idiom": "tv", "scale": f"{scale}x"}
                       for scale in scales], "info": INFO}


def layer_images(size, art):
    """The icon's three layers at SIZE, drawn with make_brand_art's ART module: the opaque sky, the
    sight's glow and the sight itself, so the glow floats between them as the icon tilts."""
    s = art.SUPERSAMPLE
    width, height = size[0] * s, size[1] * s
    back = art.gradient((width, height), (art.SKY_TOP, art.SKY_BOTTOM))
    art.vignette(back, 0.45)
    cx, tip, blade = width * 0.5, height * 0.46, height * 0.98
    middle = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    art.sight_glow(middle, cx, tip, blade)
    front = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    art.sight_picture(front, cx, tip, blade, with_glow=False)
    return {name: image.resize(size, Image.LANCZOS) for name, image in
            (("Back", back.convert("RGB")), ("Middle", middle), ("Front", front))}


def top_shelf_image(size, art, font_path):
    """The Top Shelf image at SIZE: the Steam banner's design, the title left, the sight right."""
    s = art.SUPERSAMPLE
    width, height = size[0] * s, size[1] * s
    image = art.gradient((width, height), (art.SKY_TOP, art.SKY_BOTTOM))
    art.sight_picture(image, width - 0.62 * height, 0.42 * height, 0.82 * height)
    art.vignette(image, 0.45)
    art.title(image, font_path, ("IRON SIGHTS",), (round(0.09 * height), round(0.40 * height), round(1.45 * height)))
    return image.resize(size, Image.LANCZOS).convert("RGB")


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2, sort_keys=True) + "\n", newline="\n")


def save_png(image, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path, optimize=True)
    print(path)


def render_icons(art, assets=ASSETS):
    """The catalog's folders and JSON, and the icon stacks' layers."""
    write_json(assets / "Contents.json", {"info": INFO})
    brand = assets / BRAND
    write_json(brand / "Contents.json", brand_contents())
    for name, size, scales in ICON_STACKS:
        stack = brand / name
        write_json(stack / "Contents.json",
                   {"info": INFO, "layers": [{"filename": f"{layer}.imagestacklayer"} for layer in LAYERS]})
        drawn = {scale: layer_images((size[0] * scale, size[1] * scale), art) for scale in scales}
        for layer in LAYERS:
            folder = stack / f"{layer}.imagestacklayer"
            write_json(folder / "Contents.json", {"info": INFO})
            write_json(folder / "Content.imageset/Contents.json", imageset_contents(layer.lower(), scales))
            for scale in scales:
                save_png(drawn[scale][layer], folder / f"Content.imageset/{layer.lower()}@{scale}x.png")


def render_top_shelf(art, font_path, assets=ASSETS):
    """The two Top Shelf images, at 1x and 2x; they need the title's font."""
    for name, _, size in TOP_SHELF:
        folder = assets / BRAND / name
        write_json(folder / "Contents.json", imageset_contents("top-shelf", (1, 2)))
        for scale in (1, 2):
            save_png(top_shelf_image((size[0] * scale, size[1] * scale), art, font_path),
                     folder / f"top-shelf@{scale}x.png")


def outputs(assets=ASSETS):
    """Every file the catalog holds, in a fixed order, for brand-art.sha256."""
    brand = assets / BRAND
    files = [assets / "Contents.json", brand / "Contents.json"]
    for name, _, scales in ICON_STACKS:
        files.append(brand / name / "Contents.json")
        for layer in LAYERS:
            folder = brand / name / f"{layer}.imagestacklayer"
            files += [folder / "Contents.json", folder / "Content.imageset/Contents.json"]
            files += [folder / f"Content.imageset/{layer.lower()}@{scale}x.png" for scale in scales]
    for name, _, _ in TOP_SHELF:
        files += [brand / name / "Contents.json"]
        files += [brand / name / f"top-shelf@{scale}x.png" for scale in (1, 2)]
    return files
