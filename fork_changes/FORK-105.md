# FORK-105 — Options sheets: values and the page counter keep clear of long labels and titles

**Status:** implemented on 2026-11-29 at the owner's request, after captures
for FORK-045's renaming showed two overlaps on the folder's Aiming and
Movement sheet. Windows build only; see Validation.

**Inherited behaviour:** Project Midas 1.0.2b's Options folder sheets
(`constructor_menu1C_portsheet` in `front.c`) draw every value at one fixed
column, `PORT_SHEET_VALUE_X` (190), and a multi-page sheet's `1/2` counter at
that same column on the title line. Upstream's labels and titles fit. Two of
the fork's do not: the label **Noclip View Distance** (FORK-072) ran into its
value, and the title **AIMING AND MOVEMENT** (FORK-044) ran under the counter.
One row already had its own column, Always Crosshair Size at 228.

**Now:**

- `portSheetValueX` (`front.c`) gives a sheet's value column:
  `PORT_SHEET_VALUE_X`, or further right when any label with a value, on any
  of the sheet's pages, would come within `PORT_SHEET_VALUE_GAP` (12 units) of
  it, up to `PORT_SHEET_VALUE_X_MAX` (228). The whole column moves, the same
  on every page of the sheet, so values stay in line and do not jump when the
  page turns. Rows without a value (pages, actions, notes) are not counted,
  and Always Crosshair Size keeps its own column. The two-column sheet, whose
  values are right-aligned, is unchanged.
- The values, the open drop-down list (`portSheetListBox`) and the pad
  cursor's jump from the tabs onto a row all use that column.
- The page counter sits at the column, or 12 units past the title when the
  title reaches further.
- Sheets this moves, by the captures: Aiming and Movement, HUD Additions,
  Port Options, General Control Options and the rebind pages, each by 38
  units or fewer. Video, HUD, General Settings, Controller, Mouse and
  Keyboard and System show no visible move; a sheet whose labels already
  keep the gap is unchanged by construction.
- Input is unchanged for keyboard, mouse, gamepad and touch: rows are picked
  by their line, not by the value's x. The watch pages are a separate layout
  and are untouched.

The column is worked out each frame a sheet is drawn, by measuring the
sheet's labels. No smoke benchmark or profile was taken: the benchmark plays
missions and this code runs only while an Options sheet is open in the front
end.

**Sources:** [front.c](../src/game/front.c), an upstream-owned file; the change
is one helper, its two constants and four call sites in the port's sheet code.
**Validation:** 1280x720 captures of sixteen sheet pages from an isolated
Debug build (`build_win/hd-prototype`), taken with a temporary copy of
`audit_sights.ps1` whose `GE_MENU` and `GE_SHEETPAGE` named each page:
Aiming and Movement 1 and 2, HUD Additions, Port Options, Video, the five
rebind pages, General Settings, HUD, Mouse and Keyboard, Controller, General
Control Options and System. On each, every label is clear of its value, the
values are in one column and the counter is clear of the title; the longest
bind value ends well short of the tabs. Not captured: an open drop-down list
at a moved column. The hand gallery was regenerated with that executable and
changed 0 image cells. Linux and browser builds were not run.
