#!/usr/bin/env python3
"""Draw the HUD font's infinity glyph (FORK-100) and write it as C source.

The Infinite Ammo cheat shows its reserve as an infinity sign, which none of
the HUD font's 94 ROM glyphs has. This draws one from scratch, at the size of
the font's small capitals: a lemniscate of Gerono (x = cos t, y = sin t cos t)
stroked about as thick as the font's digits and anti-aliased by supersampling,
so no ROM-derived pixel is in it (the open assets plan's provenance rule).

It draws the sign twice, over the same texel box:

- the ROM-sized bitmap (13 by 5 texels, rows padded to 16), which the
  Original fonts draw, with the ROM glyphs' stroke and peak; and
- an 8x mask over the padded bitmap (128 by 40), which the renderer draws
  in its place under the Enhanced and Iron Sights font styles
  (port/fast3d/hd_glyphs.cpp), with the Enhanced pack's stroke (about 11 of
  its 64 texels a glyph) and peak (210).

It writes port/src/port_text_infinity.inc, which port/src/port_text_extra.c
includes.

    python scripts/port/make_infinity_glyph.py           # write the file
    python scripts/port/make_infinity_glyph.py --check   # fail if it is stale

Standard library only.
"""
import argparse
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "port" / "src" / "port_text_infinity.inc"

WIDTH = 13            # texels; two digits' width less the gap between them
STRIDE = (WIDTH + 7) & ~7
INK_TOP = 1.0         # the stroke's outer edges, in texels from the box's top
INK_BOTTOM = 6.0
INSET = 0.7           # the stroke centre's distance from the left and right edges
SEGMENTS = 400

ROM_STROKE = 1.2      # the ROM digits are about 1.2 to 1.3 texels thick
ROM_PEAK = 232        # the ROM glyphs' strokes peak near 230
ROM_SUPERSAMPLE = 8

HD_SCALE = 8          # the Enhanced masks' texels per ROM texel
HD_STROKE = 1.375     # the Enhanced digits' strokes: about 11 of 8 mask texels a ROM texel
HD_PEAK = 210         # the Enhanced digits' peak
HD_SUPERSAMPLE = 4


def centre_line(stroke):
    """The curve's centre line in texel coordinates, for a stroke of that width."""
    top, bottom = INK_TOP + stroke / 2, INK_BOTTOM - stroke / 2
    left, right = INSET, WIDTH - INSET
    points = []
    for i in range(SEGMENTS + 1):
        t = 2 * math.pi * i / SEGMENTS
        x, y = math.cos(t), math.sin(t) * math.cos(t) * 2  # y peaks at +-1
        points.append((left + (x + 1) / 2 * (right - left), top + (y + 1) / 2 * (bottom - top)))
    return points


def raster(stroke, peak, scale, supersample, columns, row_top, rows):
    """Rows of 8-bit coverage: `columns` by `rows` pixels of 1/scale texel,
    the first row starting at texel y = row_top. Each segment paints the
    samples within half a stroke of it, so only nearby samples are tested."""
    per_texel = scale * supersample
    width, height = columns * supersample, rows * supersample
    hit = bytearray(width * height)
    radius = stroke / 2
    limit = radius * radius
    points = centre_line(stroke)
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        dx, dy = bx - ax, by - ay
        length = dx * dx + dy * dy
        x0 = max(0, int(math.floor((min(ax, bx) - radius) * per_texel - 0.5)))
        x1 = min(width - 1, int(math.ceil((max(ax, bx) + radius) * per_texel - 0.5)))
        y0 = max(0, int(math.floor((min(ay, by) - radius - row_top) * per_texel - 0.5)))
        y1 = min(height - 1, int(math.ceil((max(ay, by) + radius - row_top) * per_texel - 0.5)))
        for j in range(y0, y1 + 1):
            py = row_top + (j + 0.5) / per_texel
            base = j * width
            for i in range(x0, x1 + 1):
                if hit[base + i]:
                    continue
                px = (i + 0.5) / per_texel
                u = 0.0 if length == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / length))
                qx, qy = ax + u * dx - px, ay + u * dy - py
                if qx * qx + qy * qy <= limit:
                    hit[base + i] = 1
    image = []
    for r in range(rows):
        row = []
        for c in range(columns):
            count = sum(hit[(r * supersample + sy) * width + c * supersample + sx]
                        for sy in range(supersample) for sx in range(supersample))
            row.append(round(peak * count / supersample ** 2))
        image.append(row)
    return image


def rom_rows():
    """The ROM-sized bitmap trimmed to its ink, and the texel row it starts on."""
    image = raster(ROM_STROKE, ROM_PEAK, 1, ROM_SUPERSAMPLE, WIDTH, 0.0, math.ceil(INK_BOTTOM))
    top = 0
    while image and not any(image[0]):
        image.pop(0)
        top += 1
    while image and not any(image[-1]):
        image.pop()
    return image, top


def hd_rows(top, rows):
    """The 8x mask over the padded bitmap's box (STRIDE by `rows` texels)."""
    return raster(HD_STROKE, HD_PEAK, HD_SCALE, HD_SUPERSAMPLE, STRIDE * HD_SCALE, float(top), rows * HD_SCALE)


def array_lines(declaration, image, width):
    lines = [declaration + " = {"]
    for row in image:
        padded = row + [0] * (width - len(row))
        for k in range(0, width, 16):
            lines.append("    " + ", ".join(f"{v:3d}" for v in padded[k:k + 16]) + ",")
    lines.append("};")
    return lines


def source():
    """The .inc text: the padded row-major I8 bitmap textRenderGlyph loads, and its 8x mask."""
    image, top = rom_rows()
    hd = hd_rows(top, len(image))
    lines = [
        "/* Generated by scripts/port/make_infinity_glyph.py (FORK-100); do not edit. */",
        f"#define PORT_TEXT_INFINITY_WIDTH {WIDTH}",
        f"#define PORT_TEXT_INFINITY_HEIGHT {len(image)}",
        f"#define PORT_TEXT_INFINITY_STRIDE {STRIDE}",
        f"#define PORT_TEXT_INFINITY_HD_SCALE {HD_SCALE}",
        "#define PORT_TEXT_INFINITY_HD_WIDTH (PORT_TEXT_INFINITY_STRIDE * PORT_TEXT_INFINITY_HD_SCALE)",
        "#define PORT_TEXT_INFINITY_HD_HEIGHT (PORT_TEXT_INFINITY_HEIGHT * PORT_TEXT_INFINITY_HD_SCALE)",
    ]
    lines += array_lines("static u8 sPortTextInfinityPixels[PORT_TEXT_INFINITY_STRIDE * PORT_TEXT_INFINITY_HEIGHT]",
                         image, STRIDE)
    lines += array_lines("static const u8 sPortTextInfinityHd[PORT_TEXT_INFINITY_HD_WIDTH * PORT_TEXT_INFINITY_HD_HEIGHT]",
                         hd, STRIDE * HD_SCALE)
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="fail if the written file is stale")
    args = parser.parse_args()
    text = source()
    if args.check:
        current = OUTPUT.read_text(encoding="utf-8") if OUTPUT.exists() else ""
        if current != text:
            print(f"{OUTPUT.relative_to(ROOT)} is stale; run scripts/port/make_infinity_glyph.py", file=sys.stderr)
            return 1
        print(f"OK: {OUTPUT.relative_to(ROOT)} matches its generator")
        return 0
    OUTPUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUTPUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
