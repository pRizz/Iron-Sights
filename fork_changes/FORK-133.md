# FORK-133 — Standard controller layouts: L1 no longer toggles Classic Mode

**Status:** Changed on 2026-12-19 at the owner's request, as the owner's
own preference ("an opinionated choice"). Not play-tested: the change is
three lines of the shipped layouts file and a regression check.

**Inherited behaviour:** upstream's three Standard layouts in
`tools/gamecontrollerdefault.txt` (PlayStation, Switch and Xbox; the
layout a modern controller gets when the player has chosen none) end with
`classic_toggle=leftshoulder`: in play, L1 / LB / L switches Classic Mode
on or off, as Tab does on the keyboard. The three Pro layouts never bound
it. All three lines were there at the inherited baseline.

**Now:** no shipped layout binds `classic_toggle`. On a Standard layout
the left shoulder does nothing in play while the pad is port-driven; it
is still the watch's previous page (`watch_prev=leftshoulder`) and the
N64's L for a pad switched to N64 mode (`l=leftshoulder`). Classic Mode
is still reached with Tab, from its settings page, by binding the
Classic Mode row in Controls to any button (the row is on every device's
list, `sBindsAllExtra` in `port/src/port_watchpages.c`), and on an N64
pad by Hold L+R = Classic Mode (`padN_lr_classic`). Next gadget stays on
B (Circle on a DualSense, A by position on a Switch pad); the owner asked
about moving gadget cycling to L1 and chose only to remove the binding.

**Why:** a shoulder button that changes the whole game's look and
controls is easy to press by accident, and the owner did not want it on
by default.

**Since 2026-12-21** the three Standard lines end with
`achievement_challenges=leftshoulder` ([FORK-136](FORK-136.md)): in a
build with RetroAchievements, which the Windows, Linux and macOS
releases are since 2026-12-26, the left
shoulder opens the achievement challenges under way into cards. Every
other build passes over that key, and there the left shoulder still
does nothing in play.

**Who gets it:** a pad on a built-in layout is seeded from the file each
run (`inputDefaultTokensForSlot` in `port/src/input_pc.c`), so it loses
the binding with the new build. A pad whose bindings were written to
`midas.ini` keeps `padN_classic_toggle` as saved: that happens when a
layout is applied in Controls or any control is rebound (the game then
writes the whole built-in layout out as keys). There it is cleared on the
Classic Mode row in Controls, or by applying the Standard layout again.
The compiled fallback used when the file is missing
(`inputDefaultTokensBuiltin`) never bound it. The browser, macOS and
Apple TV builds ship the same file.

**Upstream overlap:** `tools/gamecontrollerdefault.txt` is upstream's
file and the Standard layout is a contributor's (the file's header
credits it). A later upstream merge that touches these three lines must
keep `classic_toggle` off them; the header says so and names this entry.

**Sources:** [the layouts file](../tools/gamecontrollerdefault.txt) (the
three Standard lines and the header's description of the layout);
[test_remote_layout.c](../scripts/port/test_remote_layout.c)
(`no_shipped_layout_binds_classic_mode`).

**Validation:** `bash scripts/port/test_remote_layout.sh` reads the
shipped file and fails if any layout line holds `classic_toggle=`; it
passed at 32 and 64 bits in the `goldeneye` image on 2026-12-19, with
`test_harness_widths.sh`. Not done: a controller in play on any
platform.
