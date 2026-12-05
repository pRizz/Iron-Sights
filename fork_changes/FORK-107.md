# FORK-107 — Watch text keeps the letters that hang below the line (Q, comma)

**Status:** implemented on 2026-11-29 after the owner reported that the
watch's Quicksave and Quickload rows had lost their Q. Windows build only; the
owner play-tested it on 2026-11-29. See Validation.

**Inherited behaviour:** Rare's `draw_options_labels` (`options.c`) draws the
watch's row labels, buttons, hint lines and drop-down entries, and clips each
to a box exactly as tall as its measured lines, 10 rows a line. The port's
watch pages (inherited from Project Midas) draw every row's label through it.
`textRenderGlyph` (`textrelated.c`) draws nothing for a glyph that crosses the
bottom of its clip box: the clipped rectangle's lower edge is written in whole
pixels where the rectangle wants quarter pixels, so it ends above its own top.
The pen still moves on, leaving a gap. Bank Gothic's table in the ROM (read
from the `fontbankgothic` segment)
has nine that end below row 10: `Q`, the small capital `q`, `,`, `;` and `$`
at row 11, `{` and `}` at 12, `_` and `|` at 13.

The fork's bind rows **Quicksave** and **Quickload** are the only row labels
with a Q, and the watch shows labels in small capitals, so they read
"uicksave" and "uickload". The Custom Texture Packs page (FORK-053) lost the
comma of "They win over HD Textures,". The value column was not affected:
upstream's `portWatchDrawValueAt` already passed a box 8 rows taller, for the
bind list's key names.

**Now:** on the port build `draw_options_labels` passes the text a clip box
`PORT_OPTLABEL_CLIP_BELOW` (8) rows taller than the measured lines, and
`portWatchDrawValueAt` uses the same constant in place of its literal 8. The
plate behind a button row still ends at the measured line, and the text's
position, width and measuring are unchanged, so nothing moves. The outlined
draw of a row being edited goes through `textDrawGlyphQuad`, whose code clips
the tail by one row instead of dropping the glyph (not captured before the
change); it now draws it whole too.

`textRenderGlyph`'s clipped rectangle is left as Rare wrote it. Scaling its
lower edge would draw these glyphs with their tails cut off, which is still
wrong here, and would change every clipped text draw in the game.

No setting. Input is unchanged for keyboard, mouse, gamepad and touch: only
the clip height passed to the text draw differs. No smoke benchmark or
profile was taken: the benchmark plays missions, and this code runs only
while the watch's option pages are open. It adds no asset, texture, shader or
file read, so no late-load audit was run.

**Sources:** [options.c](../src/game/options.c), an upstream-owned file; the
change is one constant, one local in `draw_options_labels` and the two clip
heights it passes, and the constant's use in `portWatchDrawValueAt`.
**Validation:** 1280x960 captures of the watch on Dam (`GE_WATCHPAGE`,
Original font, hidden window, a temporary copy of `audit_sights.ps1`'s Watch
mode), before and after, from the worktree's Windows build. Before: the bind
list read "uicksave" and "uickload", and `GE_GLYPHDUMP` showed the label
drawing the small capital `q` (glyph 80, 8 rows from row 3). After: both rows
show the Q, plain and outlined while the row waits for a key; the Custom
Texture Packs line has its comma; the open Number Format list shows `1,000`
(that list was not captured before). Before and after differ only inside the
two Q cells of the bind list and the comma's cell of the texture page. The
hand gallery was regenerated with that executable and changed 0 image cells;
`verify` passes. The 64-bit gate, `narrowing --check`, `unprototyped --check`
and `lp64_pointer_types.py check` pass on `build/lp64/gate` and `gate-video`
in the x86_64 container (the MinGW x64 tree was not configured), as do
`lp64_casts.py check` and `lp64_overlays.py check --no-defects` on the host.
Not captured: the Enhanced and Iron Sights font styles (the clip test reads
the same glyph table in each), a controller's name line, and multiplayer's
split watch. Linux and browser builds were not run.
