# FORK-038 — In-game browser hitch notice

**Status:** Implemented for active browser gameplay; the notice is a timing
signal, not a diagnosis of memory pressure or graphics hardware.

The browser player uses its existing animation-frame monitor to detect one
gap of at least one second or two gaps of at least 500 ms within a minute
after five seconds of active play. It resets the baseline while the game is
paused, loading, hidden or unfocused, and warns once per page session. The
non-interactive notice disappears after 12 seconds and suggests closing extra
browser tabs or apps if hitches continue. No system resource probe, saved
setting, network request or additional frame loop is added. This is a fork
browser UI addition over the inherited game and complements the private
diagnostics in FORK-037. Since 2026-12-05 it sits in a column with the
slow-picture notice of FORK-120 (`.play-notices`), which positions both; its
rule, text and 12 seconds are unchanged.

**Sources:** [detector](../web/src/hitch-notice.ts),
[capture hook](../web/src/capture.ts), [player notice](../web/src/player.tsx),
[styling](../web/src/player.css), [tests](../web/src/hitch-notice.test.ts),
[WEB-006](../scripts/port/web_target_progress.md).
**Validation:** Web tests and typecheck, production site assembly, exact public
artifact verification, Prettier and repository standards checks passed. Unit
and capture tests cover thresholds, inactive reset and one notice per session.
