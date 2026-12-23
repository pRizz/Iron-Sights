# FORK-140 — Menu rows: the cursor picks the nearest row

**Status:** on `main` since 2026-12-23, at the owner's request, who found
that a cursor a little above a row of the Options screen picked the row
before it. The owner tried the installed build and approved it; see
Validation.

**Inherited behaviour:** in Project Midas's Options folder (`front.c`) a
row's cursor band starts at the row's own top and runs to the next row's
top, so the empty space under a row is all that row's and none of the
space above it is.

- **The Options screen** (`MENU_PORT_OPTIONS`, and the Gameplay and Audio
  Visual lists that reuse it): rows 32 units apart, each with a highlight
  box 16 tall from `y - 2`. A band ran from its box's top for 32 units, so
  the 16 units under a box picked that row and a cursor anywhere above the
  next box still picked the row before.
- **The settings pages** (`portSheetSlotHit`): lines 20 apart, their text
  14 tall. A band ran from 1 above its text for 20 units: 1 above, 5 below.
- **The original game's own mode screen**, whose row positions the Options
  screen copies (220, 252, 284), changes row at 243 and 275: about half
  way between two rows. The Options screen did not follow it.

**Now:** a band takes half of the space above its row and half of the
space below, so the cursor picks the row it is nearest to
(`port/src/port_menu_rows.c`).

- **The Options screen:** a row begins 8 units above its box, half of the
  16 between two boxes (`portMenuRowNearest`). Above the first row is
  still the first and below the last still the last, as before.
- **The settings pages:** a band begins 3 units above its text where the
  lines are 20 apart, and 1 above where a page has drawn them 16 apart to
  make room for its help, which is where it was (`portMenuRowBandTop`).
  The bands still meet, so no height between the first band and the last
  picks nothing. A keyboard or D-pad step puts the cursor on the middle of
  the new band, 2 units higher than it did, on the middle of the text.
- **Not changed:** the drop-down lists, whose rows have no space between
  them; the watch, which already takes a band around each row's text
  (3 above, 11 below); the original game's own menus; which column of a
  two-column page a cursor is in; and what is drawn. No setting.
- **Each input:** a mouse and a controller's stick cursor pick the nearest
  row; keyboard and D-pad steps land on a row's middle as before; a
  browser tap between two rows goes to the nearer one. Nothing needs an
  input another cannot send.

**Shared hooks, for later merges:** `front.c` is upstream's file. The
change there is the include, the Options screen's row loop replaced by
one call, a new `portSheetSlotBandTop` beside `portSheetSlotHit`, which
uses it, and the step's cursor height. The rule is in the fork's own
`port/src/port_menu_rows.c`.

**Sources:** `port/include/port_menu_rows.h`, `port/src/port_menu_rows.c`,
`src/game/front.c`, `scripts/port/test_menu_rows.c`,
`scripts/port/test_menu_rows.sh`, `.github/workflows/windows-release.yml`.

**Validation:**

- `bash scripts/port/test_menu_rows.sh` passes at 32 and 64 bits: the
  boundary heights of the Options screen's list; for lists of 1 to 7 rows
  and for settings pages with lines 14 to 32 apart, that at every height
  no row is nearer than the one picked; that a page's bands meet; and the
  band tops at 20, 16 and 14 apart. The release workflow's harness leg
  runs it.
- Hidden pictures of the ordinary Windows build with the cursor parked by
  `GE_CURSOR`: 5 units above **2. Control**'s box on the Options screen
  (six rows), Control is highlighted, where Gameplay was before; 1 unit
  above **Combat Feedback**'s box on the Iron Sights page, Combat Feedback
  is highlighted, where Aiming and Movement was before.
- The settings placement, reset and PERF marker checks pass. The Windows
  build has no warning, with the RetroAchievements switch off and on.
- The 64-bit gate passes on CI's three trees (405, 456 and 454 files, none
  failed, no narrowing, 3 allowed unprototyped calls, 121 pointer-only
  types) and on the two trees with `GE_RETROACHIEVEMENTS` and
  `GE_RA_STUDY` on (502 and 500, none failed, no narrowing, only the two
  allowed unprototyped calls); `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects` pass, and `test_harness_widths.sh`
  finds the new harness in the workflow.
- **The owner's try (2026-12-23):** the owner had the build of `78227aa0`
  installed as the main game exe, said it "feels much better" and asked
  for the push. Which menus and which inputs the owner tried was not
  said.
- **Not verified:** a controller's stick and a touch were not tried by
  this work. The browser build was not built or run for it: it compiles
  the same rule.
  The two-column pages and a page with its lines drawn closer were not
  pictured; the harness covers their band heights.
