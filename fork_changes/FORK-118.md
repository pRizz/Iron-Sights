# FORK-118 — Upstream Random Blood integration (baseline `adfbbf81`)

**Status:** merged in a working branch on 2026-12-05 at the owner's request,
after the owner read a summary of what upstream had added and chose to take
it now, with upstream's function kept and the two-line 64-bit change below. A
Windows build was installed for the owner to play. Not pushed when this was
written.

Merged upstream `main`, `adfbbf817cda21fe5918a56cf3292f84ed93e9e4`
(2026-11-08), into the fork at `a83ec28d`. This deliberately advances the
comparison baseline from 1.0.2b,
`9062f9f120b7f64d39e5db59500ed50e8e7a6686`, to that commit. Upstream has not
tagged or released it, and its `CHANGELOG.md` is unchanged. As with FORK-026
the fork's history is kept by a merge.

**What upstream added (upstream work, not the fork's).** One change, upstream's
pull request 114, in eight files (296 lines added, 2 removed):

- A Random Blood toggle, `[display] random_blood`, default 0, on upstream's
  Port Options page in the folder and on the watch, with a help line and the
  environment switch `GE_RANDOMBLOOD`.
- `chrCreateBloodStainRandom` in `src/game/chr.c`, a copy of
  `chrCreateBloodStain`. `chrHandleBulletHit` calls the copy whenever the
  Paintball cheat is on, and the original otherwise.
- With the option on, each stain picks a colour: one time in eight a grey,
  otherwise a random red, green and blue, each at least 50. With it off the
  copy does what the original does and draws no extra random number, so play
  with Paintball on and Random Blood off is as before.
- As upstream wrote it, the colour is added to the hit part's vertex colours
  (a second stain on the same vertices adds again, and a byte can wrap) and
  set outright on the linked part's. The owner chose to leave that as it is.
  This is read from the code; the fork has not measured it.

**Fork resolutions.**

- `port/src/headless_stubs.c` was the one conflict: both sides had added at
  the end of the file. Both are kept, with upstream's `portRandomBlood` stub
  where upstream has it.
- 64 bits: the copy read a collision vertex's link as
  `Vertex.CollisionRelatedNode`, a member the fork has only at 32 bits. Its
  two reads now go through `VERTEX_COLLISION_NODE` with the record's
  `BaseAddr`, as the fork's `chrCreateBloodStain` does. Without this the
  64-bit builds do not compile. It is the fork's only change to the copy.
- `scripts/port/lp64_overlays_reviewed.txt` has 26 new lines for the copy's
  casts, each with the verdict and reason of the same cast in
  `chrCreateBloodStain` (the three colour writes take the reason of the alpha
  write beside them). `lp64_overlays.py check` now counts 1,661 sites and 107
  measured lines, and `test_lp64_overlays.py` pins 1,032 `record` sites
  (1,006 before).
- Settings: `scripts/port/settings_upstream_keys.txt` is refreshed at the new
  baseline, which adds `random_blood`, so the row stays on upstream's page
  under upstream's name. It is in the Port Options list of
  `port/src/port_settings_reset.c`, so Reset This Page and Reset Settings
  cover it, and `tools/midas_ini_help.txt` has its line.
- Left as upstream wrote them: the label, the help text, the row's place,
  `GE_RANDOMBLOOD` at the end of `port/src/port_console_env.h`'s list, and
  `port/src/video.c` ending without a newline.
- The option is an ordinary toggle row on an existing page, so each input
  confirms and backs out of it as it does the rows beside it.
- Nothing is drawn or computed each frame (the function is chosen once for a
  bullet that hits a character) and nothing new is loaded, so the change owes
  no benchmark and no late-load audit. Dead Bodies Kept (FORK-114) keeps a
  coloured stain as it keeps any other; the stain store is not resized.

**Sources:** [the stain functions](../src/game/chr.c),
[the setting](../port/src/video.c), [its row](../port/src/port_options.c),
[help](../port/src/port_option_help.c), [INI help](../tools/midas_ini_help.txt),
[folder page](../src/game/front.c), [watch page](../port/src/port_watchpages.c),
[reset list](../port/src/port_settings_reset.c),
[headless stub](../port/src/headless_stubs.c),
[upstream keys](../scripts/port/settings_upstream_keys.txt),
[reviewed overlays](../scripts/port/lp64_overlays_reviewed.txt),
[the link macro](../src/bondtypes.h).
**Validation (2026-12-05, Windows and the x86_64 container):**
a trial merge in a scratch worktree, before any change, gave the one conflict
above and seven files merged by Git. On that unchanged merge
`settings_placement.py` and `settings_reset.py` each failed naming
`random_blood`, and `lp64_overlays.py check --no-defects` listed 24
unreviewed sites in the copy (26 once its two link reads use the macro).
After the resolutions: both settings checks pass
(`test_settings_placement.py` 6 tests, `test_settings_reset.py` 7);
`lp64_overlays.py check --no-defects` prints `OK: 1661 sites, all reviewed`,
`test_lp64_overlays.py` passes 88 tests and `test_lp64_overlays_check.py` 29;
`lp64_casts.py check` allows its 24 casts. In the x86_64 container the 64-bit
gate compiled `build/lp64/gate` (387 files), `gate-video` (430) and
`gate-mingw` (428) with none failed; `narrowing --check` found none,
`unprototyped --check` its 3 allowed calls and `lp64_pointer_types.py check`
its 121 pinned types. The 32-bit Windows build from `worktree_build.py`
passes. `hand_gallery.py generate` with that executable verified 108 cases in
each of two passes and changed no image cell. `whats_new.py` and
`bright-builds-check.ts all` pass. Not run: Random Blood itself in play (the
owner's play-test covers it; the gallery's captures are the only runs of the
merged game), a 64-bit link or run (the gate only compiles), the browser and
macOS builds, and the `test_*.sh` harnesses, none of which compiles a changed
file. CI runs those builds and harnesses after a push.
