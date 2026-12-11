# FORK-126 — Look Sensitivity and ADS Sensitivity for the controller's Look stick

**Status:** Implemented on 2026-12-10, every platform. The owner plays the
Apple TV build with a DualSense: aiming felt too fast, above all in ADS, and
lowering Stick Sensitivity to slow it also slowed walking. Not yet tried on
the Apple TV or with a real controller in play.

**Inherited behaviour:** Upstream's Stick Sensitivity (`[input]
stick_scale`, 0.5 to 3.0, default 1.0) multiplies every stick axis after
its deadzone, the Move stick's and the Look stick's alike
(`inputAxisScaleDz` in `port/src/input_pc.c`). Below 1.0 the Move stick can
no longer reach full deflection, so the player walks where they ran. Its
help line said it multiplied the Move stick only, which was wrong. The mouse
already had a speed of its own for aiming (`mouse_sens_aim`, Aim
Sensitivity); the controller had none.

**Now:** two rows on **Gameplay > Iron Sights > Aiming and Movement**, in
the Options folder and the watch, after Visual ADS Kick:
- **Look Sensitivity** (`[input] stick_scale_look`, 0.1 to 2.0 in tenths,
  default 1.0) multiplies the Look stick only.
- **ADS Sensitivity** (`[input] stick_scale_ads`, 0.1 to 2.0, default 0.6
  since 2026-12-10, 1.0 before)
  multiplies the Look stick again while that stick's player aims: in ADS, or
  in the original aim mode, where the Look stick moves the crosshair. It is
  the controller's counterpart to the mouse's Aim Sensitivity.

The Look stick's multiplier is Stick Sensitivity times Look Sensitivity, and
times ADS Sensitivity while aiming; the Move stick's stays Stick Sensitivity
alone, so walking and running are unchanged. At the defaults nothing
changes. A value at or below zero, which only a hand-edited midas.ini can
hold, reads as 1.0. Stick Sensitivity's help line now says it multiplies
both sticks.

Both keys are global, not in the per-device record (`sDevRecShared`) that
carries `stick_scale` from one controller to the next; a player who wants
them per controller sets them again. The keyboard's Look keys, the mouse and
browser touch look are not sticks and do not take them.

**How.** `port/include/port_stick_scale.h` holds the rule as one pure
function, `portStickScaleFor`. `inputAxisScaleDz` takes its multiplier as an
argument: `inputAxisScale` (Move) passes Stick Sensitivity's, and
`inputAxisScaleLook` (every Look stick read: the custom-map twin stick, the
raw DInput fallback, and both mapped-controller paths) passes the Look
stick's for its slot. Whether a slot's player aims is a short deadline,
`s_PadAiming`, set by `portInputPadAiming`. `portStickAimTick`
(`port/src/port_stick_aim.c`, `#ifdef GE_VIDEO`) calls it each tick of
player N for pad N with `portAdsActive() || insightaimmode`, while controls
are live. A player who stops ticking reads as not aiming after
`PORT_TWIN_LATCH_MS`. The pad is read before the tick, so the stick follows
the aim of the tick before.

`portStickAimTick` is called first thing in `portAimAssistTick`
(`port/src/port_ads_aim_assist.c`, FORK-109), the controller-aiming tick
that `bondview2.c` runs for each player right after `portAdsTick`. It was
first called from `portAdsTick` itself, but `joy_port.c` and `bondview2.c`
are strict hand-gallery inputs (AGENTS.md), and a change there that draws
nothing differently would still need the gallery regenerated on a machine
that can render. `scripts/port/test_ads_aim_assist.c`, which includes the
aim assist source, stubs `portStickAimTick`. No upstream game file changed
behaviour; `src/game/front.c` gained the two folder rows and a corrected
comment.

**Setting placement.** The option rows (`port_options.c`, `TENTHS`,
category Controller for the console), the folder rows (`front.c
port_sheet_rows_is_aim`), the watch rows (`port_watchpages.c sIsAim`), the
Aiming and Movement reset list (`port_settings_reset.c sResetIsAim`), help
lines (`port_option_help.c`), `tools/midas_ini_help.txt` and the default
midas.ini writer (`video.c`). Stick Sensitivity stays on upstream's
controller page.

**Input.** The rows are ordinary option rows: keyboard and gamepad step them
either way with left and right and confirm with A or Enter; mouse and
browser touch step them with a click or tap (A), which wraps from 2.0 to
0.1, as Aim Sensitivity does.

**Validation (2026-12-10).** `bash scripts/port/test_stick_scale.sh`
(new, run by the Windows release workflow) checks the rule: the Move stick
ignores both settings, the Look stick takes Look Sensitivity, aiming
stacks ADS Sensitivity, the defaults change nothing, and non-positive values
read as 1.0; it failed when the Move stick was made to take them.
`test_ads.sh`, `settings_placement.py`, `settings_reset.py` and
`test_harness_widths.sh` pass, and `hand_gallery.py verify` reports only the
non-strict pending inputs it reported before the change. The Mac's 64-bit video and headless trees (`build/mac/video`,
`build/mac/headless`) build and link with no new warning, and
`lp64_diagnostics.py gate`, `narrowing --check` and `unprototyped --check`
pass over `build/lp64/gate` and `gate-video` in the aarch64 container, with
`lp64_casts.py check` and `lp64_overlays.py check --no-defects`. The 32-bit
Windows and browser builds were left to CI. No render benchmark: nothing
drawn changed, and the per-frame cost is two multiplies a Look axis.

**ADS Sensitivity's default, 0.6 (owner decision, 2026-12-10).** After
playing with a DualSense on the Apple TV the owner found ADS too fast at
1.0. ADS already slows the look by its zoom, as inherited (look speed
follows the field of view over the base one, `sub_GAME_7F07FF74` in
`src/game/bondview2.c`; most guns zoom to 0.75), so with most guns aiming
now turns at about 0.45 of the hip speed. `PORT_STICK_SCALE_ADS_DEFAULT`
(`port/include/port_stick_scale.h`) holds it for the start-up value, the
written midas.ini, Reset This Page and a hand-edited value at or below
zero; Look Sensitivity's is `PORT_STICK_SCALE_LOOK_DEFAULT`, 1.0. A
midas.ini that already holds `stick_scale_ads=1.0` keeps it: the setting
shipped the same day, to the owner's devices only, so no migration.
`test_stick_scale.sh` tested the 0.6 default and the hand-edited values
red at 1.0, then green.

**The comparison profile (2026-12-10).** `lp64_equiv_profile.py`'s ALL_ON
profile, which `test_lp64_equiv_cases.py` requires to name every fork key,
lacked `stick_scale_look` and `stick_scale_ads`, so CI's harness job failed
on `main` from 9ed98190 on. It now sets them to 0.8 and 0.5, away from
their defaults; the profile's tests pass.

