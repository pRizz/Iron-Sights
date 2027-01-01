# FORK-149 — A made-up DualSense for harness runs

**Status:** Implemented 2026-12-30 with upstream 1.1.0's merge (FORK-148,
UPS-006). A harness tool, not a player's setting.

**Inherited behaviour:** Upstream has `GE_PADFX=1`, which logs what it would
send a pad, and drives that press the game's own buttons (`GE_MPDRIVE`,
`GE_DRIVE`, `GE_JOYPORT_AUTO`). None of them is a pad: SDL opens nothing, so
the code that reads a gyro or a touchpad and the reports sent back to a
controller could be tried only by a person holding one.

**Now:** `GE_VPAD=<file>` plugs one of SDL's virtual gamepads into the game
and plays the file's lines to it. It is typed as a DualSense, with its
gyro, touchpad, light, rumble and trigger reports, or as an Xbox One pad
with trigger rumble when the file's first line is `type xbox`. A line is a
poll number and a command: a button, a stick or trigger, a turning rate, a
finger on the touchpad, a console line, a focus change, unplug and plug, or
quit; the list is at the top of the source file. Every rumble, light, player
light and trigger report the game sends is logged as a `ge: vpad:` line with
its poll, and rumbles with their time in milliseconds. A hidden window never
has the keyboard, and SDL then drops a pad's input, so a run sets
`background_input=1` and begins with `focus 1`. Without the variable the
function returns at once. The browser and Apple TV builds hold an empty
function.

**Sources:** [input_vpad.c](../port/src/input_vpad.c), called from
`portInputPollTick` in `port/src/input_pc.c`; `portConRunLine` in
`port/src/port_console.c` runs its console lines.

**Validation:** The runs that used it are in FORK-127 (trigger owners) and in
the UPS-006 plan. SDL's virtual gamepad cannot say how a report feels, nor
whether a real pad's firmware takes it: it shows what is sent, and when.
