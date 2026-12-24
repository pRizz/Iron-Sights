"""Draw the download counts as one SVG (FORK-145).

download_stats.py gives this the days in order, each with its running total
and the total of each series, and writes what it returns as `downloads.svg`
on the `download-stats` branch, where the README shows it.

The picture is a still image inside an <img>, so nothing in it can be hovered
or scripted: every line is named and numbered at its end, the axis carries
the rest, and the branch's README has the figures as tables. It carries its
own surface and switches colours with the reader's light or dark preference
(dark unless light is asked for, as the repository's pages are). The colours
are the first four of a palette checked for colour-blind readers in that
order, so the order of the series is part of the design: add a series at the
end, never in the middle.

Standard library only.
"""
import datetime
import math
from xml.sax.saxutils import escape

WIDTH, HEIGHT = 880, 440
PLOT_LEFT, PLOT_RIGHT, PLOT_TOP, PLOT_BOTTOM = 56, 700, 124, 392
LABEL_X = PLOT_RIGHT + 16
LABEL_GAP = 18
MAX_POINTS = 600
MONTHS = ("Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec")
FONT = "system-ui, -apple-system, 'Segoe UI', sans-serif"

CHROME = {
    "dark": {"surface": "#191919", "ink": "#efefef", "ink2": "#9c9c9c", "grid": "#303030",
             "axis": "#474747", "ring": "rgba(255,255,255,0.10)"},
    "light": {"surface": "#ffffff", "ink": "#191919", "ink2": "#666666", "grid": "#e7e7e7",
              "axis": "#c2c2c2", "ring": "rgba(11,11,11,0.10)"},
}
SERIES_COLOURS = {
    "dark": ("#338ced", "#e76624", "#00a888", "#d28e05", "#e24d8b", "#0aac23", "#9887ef", "#eb6263"),
    "light": ("#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17", "#6a4ce2", "#ec4647"),
}


def long_date(day):
    """2026-12-24 as "24 Dec 2026"."""
    date = datetime.date.fromisoformat(day)
    return f"{date.day} {MONTHS[date.month - 1]} {date.year}"


def nice_ticks(maximum):
    """Round axis values from 0 to at least `maximum`, four to six of them."""
    maximum = max(maximum, 1)
    magnitude = 10 ** math.floor(math.log10(maximum))
    for factor in (0.2, 0.25, 0.5, 1, 2, 2.5, 5, 10):
        step = factor * magnitude
        if step >= 1 and maximum / step <= 5:
            break
    count = math.ceil(maximum / step)
    return [int(step * index) for index in range(count + 1)]


def axis_label(value, top):
    """An axis value: in full while the axis stays under 10,000, compact above."""
    if top < 10_000:
        return f"{value:,}"
    for unit, size in (("M", 1_000_000), ("K", 1_000)):
        if top >= size:
            return f"{value / size:.1f}".rstrip("0").rstrip(".") + (unit if value else "")
    return str(value)


def month_ticks(first, last, limit=8):
    """[(day, label)] for month starts between two days, at most `limit`. The
    year is given with each January and with the first tick."""
    start, end = datetime.date.fromisoformat(first), datetime.date.fromisoformat(last)
    months = []
    year, month = start.year, start.month
    while (year, month) <= (end.year, end.month):
        day = datetime.date(year, month, 1)
        if start <= day <= end:
            months.append(day)
        year, month = (year + 1, 1) if month == 12 else (year, month + 1)
    if not months:
        return [(first, long_date(first))] if first == last else [(first, long_date(first)), (last, long_date(last))]
    # Steps that keep January among the ticks; past a tick a year, whole years.
    every = next((step for step in (1, 2, 3, 4, 6, 12) if len(months) / step <= limit),
                 12 * math.ceil(len(months) / (12 * limit)))
    kept = [day for day in months if (day.year * 12 + day.month - 1) % every == 0]
    ticks = []
    for index, day in enumerate(kept):
        name = MONTHS[day.month - 1]
        ticks.append((day.isoformat(), f"{name} {day.year}" if index == 0 or day.month == 1 else name))
    return ticks


def spread_labels(positions, low, high, gap=LABEL_GAP):
    """Move labels apart until each is `gap` from the next, staying between
    `low` and `high` where they fit. Given and returned in the same order."""
    order = sorted(range(len(positions)), key=lambda index: positions[index])
    placed = []
    for index in order:
        floor = placed[-1] + gap if placed else low
        placed.append(max(positions[index], floor))
    ceiling = high
    for slot in range(len(placed) - 1, -1, -1):
        placed[slot] = min(placed[slot], ceiling)
        ceiling = placed[slot] - gap
    result = [0.0] * len(positions)
    for slot, index in enumerate(order):
        result[index] = placed[slot]
    return result


def thin(rows, limit=MAX_POINTS):
    """At most about `limit` rows, evenly taken, always with the last one."""
    if len(rows) <= limit:
        return list(rows)
    step = math.ceil(len(rows) / limit)
    kept = rows[::step]
    return kept if kept[-1] is rows[-1] else kept + [rows[-1]]


def _palette_css(scheme):
    names = dict(CHROME[scheme])
    for index, colour in enumerate(SERIES_COLOURS[scheme], start=1):
        names[f"s{index}"] = colour
    return ";".join(f"--{name}:{value}" for name, value in names.items())


def _style(maybe_scheme, series_count):
    """The stylesheet: dark, and light for a reader who prefers it; or one
    scheme alone when `maybe_scheme` names it (for looking at each)."""
    if maybe_scheme is None:
        colours = f".viz{{{_palette_css('dark')}}}@media (prefers-color-scheme: light){{.viz{{{_palette_css('light')}}}}}"
    else:
        colours = f".viz{{{_palette_css(maybe_scheme)}}}"
    rules = [
        colours,
        f"text{{font-family:{FONT}}}",
        ".surface{fill:var(--surface);stroke:var(--ring)}",
        ".ink{fill:var(--ink)}.ink2{fill:var(--ink2)}",
        ".hero{font-size:44px;font-weight:600}.title{font-size:14px;font-weight:600}",
        ".note{font-size:12px}.tick{font-size:11px;font-variant-numeric:tabular-nums}",
        ".end{font-size:13px}.value{font-weight:600}",
        ".grid{stroke:var(--grid);stroke-width:1}.axis{stroke:var(--axis);stroke-width:1}",
        ".rule{stroke:var(--ink2);stroke-width:1.5;stroke-dasharray:6 4}",
        ".leader{stroke:var(--ink2);stroke-width:1}",
        ".line{fill:none;stroke-width:2;stroke-linejoin:round;stroke-linecap:round}",
        ".dot{stroke:var(--surface);stroke-width:2}",
        ".l0{stroke:var(--ink)}.d0{fill:var(--ink)}",
    ]
    for index in range(1, series_count + 1):
        rules.append(f".l{index}{{stroke:var(--s{index})}}.d{index}{{fill:var(--s{index})}}")
    return "<style>" + "".join(rules) + "</style>"


class _Scale:
    """Where a day and a count fall in the plot."""

    def __init__(self, first, last, top):
        self.first = datetime.date.fromisoformat(first).toordinal()
        self.span = max(datetime.date.fromisoformat(last).toordinal() - self.first, 1)
        self.top = max(top, 1)

    def x(self, day):
        offset = datetime.date.fromisoformat(day).toordinal() - self.first
        return PLOT_LEFT + (PLOT_RIGHT - PLOT_LEFT) * offset / self.span

    def y(self, value):
        return PLOT_BOTTOM - (PLOT_BOTTOM - PLOT_TOP) * value / self.top


def _axes(scale, ticks, first, last):
    parts = []
    for value in ticks:
        y = scale.y(value)
        kind = "axis" if value == 0 else "grid"
        parts.append(f'<line class="{kind}" x1="{PLOT_LEFT}" x2="{PLOT_RIGHT}" y1="{y:.1f}" y2="{y:.1f}"/>')
        parts.append(f'<text class="tick ink2" x="{PLOT_LEFT - 10}" y="{y + 4:.1f}" text-anchor="end">'
                     f"{axis_label(value, ticks[-1])}</text>")
    for day, label in month_ticks(first, last):
        x = scale.x(day)
        parts.append(f'<line class="axis" x1="{x:.1f}" x2="{x:.1f}" y1="{PLOT_BOTTOM}" y2="{PLOT_BOTTOM + 5}"/>')
        parts.append(f'<text class="tick ink2" x="{x:.1f}" y="{PLOT_BOTTOM + 21}" text-anchor="middle">'
                     f"{escape(label)}</text>")
    return parts


def _counted_rule(scale, counted_from):
    """The dashed line at the first counted night, named on the sides it has room on."""
    x = scale.x(counted_from)
    room_left, room_right = x - PLOT_LEFT, PLOT_RIGHT - x
    y = PLOT_TOP - 9
    parts = [f'<line class="rule" x1="{x:.1f}" x2="{x:.1f}" y1="{PLOT_TOP - 4}" y2="{PLOT_BOTTOM}"/>']
    if room_left >= 130 and room_right >= 110:
        parts.append(f'<text class="note ink2" x="{x - 8:.1f}" y="{y}" text-anchor="end">estimate, by build date</text>')
        parts.append(f'<text class="note ink2" x="{x + 8:.1f}" y="{y}">counted nightly</text>')
    elif room_left >= 330:
        parts.append(f'<text class="note ink2" x="{x:.1f}" y="{y}" text-anchor="end">'
                     f"estimate by build date, then counted nightly from {long_date(counted_from)}</text>")
    else:
        parts.append(f'<text class="note ink2" x="{x:.1f}" y="{y}">'
                     f"counted nightly from {long_date(counted_from)}; an estimate by build date before</text>")
    return parts


def _lines_and_labels(scale, rows, lines):
    """Each line, its end dot, and its name and number beside the end."""
    points = thin(rows)
    last = rows[-1]
    end_x = scale.x(last["date"])
    parts, ends = [], []
    for index, (label, value_of) in enumerate(lines):
        path = " ".join(f"{'M' if step == 0 else 'L'}{scale.x(row['date']):.1f},{scale.y(value_of(row)):.1f}"
                        for step, row in enumerate(points))
        parts.append(f'<path class="line l{index}" d="{path}"/>')
        ends.append((index, label, value_of(last), scale.y(value_of(last))))
    label_ys = spread_labels([end[3] for end in ends], PLOT_TOP + 4, PLOT_BOTTOM)
    dots, texts = [], []
    for (index, label, value, y), label_y in zip(ends, label_ys):
        if abs(label_y - y) > 3:
            parts.append(f'<line class="leader" x1="{end_x + 7:.1f}" y1="{y:.1f}" x2="{LABEL_X - 5}" y2="{label_y:.1f}"/>')
        dots.append(f'<circle class="dot d{index}" cx="{end_x:.1f}" cy="{y:.1f}" r="5"/>')
        texts.append(f'<text class="end" x="{LABEL_X}" y="{label_y + 4.5:.1f}"><tspan class="ink2">{escape(label)}</tspan>'
                     f'<tspan class="value ink" dx="6">{value:,}</tspan></text>')
    return parts + dots + texts


def render_svg(rows, series, maybe_counted_from=None, maybe_scheme=None):
    """The chart. rows: [{"date", "total", "series": {key: count}}] in date
    order; series: ((key, label), ...) in colour order; maybe_counted_from:
    the first day that was counted and not estimated."""
    if not rows:
        raise ValueError("no days to draw")
    if len(series) > len(SERIES_COLOURS["dark"]):
        raise ValueError("more series than the palette has colours")
    first, last = rows[0]["date"], rows[-1]["date"]
    ticks = nice_ticks(max(row["total"] for row in rows))
    scale = _Scale(first, last, ticks[-1])
    total = rows[-1]["total"]
    described = ", ".join(f"{label} {rows[-1]['series'][key]:,}" for key, label in series)
    lines = [("Total", lambda row: row["total"])]
    lines += [(label, lambda row, key=key: row["series"][key]) for key, label in series]
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" class="viz" viewBox="0 0 {WIDTH} {HEIGHT}" '
        f'width="{WIDTH}" height="{HEIGHT}" role="img" aria-labelledby="title desc">',
        '<title id="title">Iron Sights downloads</title>',
        f'<desc id="desc">{total:,} downloads of the game\'s packages from GitHub releases as of '
        f"{long_date(last)}: {escape(described)}. A line for the total and for each platform, "
        f"from {long_date(first)}.</desc>",
        _style(maybe_scheme, len(series)),
        f'<rect class="surface" x="0.5" y="0.5" width="{WIDTH - 1}" height="{HEIGHT - 1}" rx="10"/>',
        '<text class="title ink" x="24" y="36">Iron Sights downloads</text>',
        f'<text class="hero ink" x="23" y="84">{total:,}</text>',
        f'<text class="note ink2" x="{WIDTH - 24}" y="36" text-anchor="end">as of {long_date(last)}</text>',
        f'<text class="note ink2" x="{WIDTH - 24}" y="54" text-anchor="end">game packages, from GitHub releases</text>',
    ]
    parts += _axes(scale, ticks, first, last)
    if maybe_counted_from is not None and first < maybe_counted_from:
        parts += _counted_rule(scale, maybe_counted_from)
    parts += _lines_and_labels(scale, rows, lines)
    parts.append("</svg>")
    return "\n".join(parts) + "\n"
