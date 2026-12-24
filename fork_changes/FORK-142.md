# FORK-142 — On-screen keyboard: a real keyboard types straight away, and paste

**Status:** implemented on 2026-12-23 at the owner's request, made while
logging in to RetroAchievements on a Mac ([FORK-136](FORK-136.md)), with the
owner's choice of when typing starts (by key or mouse, over always on a
desktop) and approval of paste. Built and checked on the Mac and in the
aarch64 Linux container. Not tried with real key presses in a window by the
session that wrote it: the owner's login is its first use. Windows and the
browser build were not built locally.

**Inherited behaviour:** upstream has no on-screen keyboard. The fork's one
keyboard (`portOskOpen` in `src/game/front.c`) is opened by all twelve
places that ask for text: the names of a control layout or config, a weapon
set and a multiplayer settings set, and a RetroAchievements username and
password. It opened on its grid for every player. A player with a real
keyboard had to walk to the TYPE WITH KEYBOARD row and press it before the
keys typed, and nothing read the clipboard.

**Now:**

- **Typing starts by itself** when the keyboard opens and the player's last
  press was a key or a mouse button (`portOskTypesAtOpen`, asked through
  `portInputP1TypesAtOpen`). It uses the record the control prompts already
  keep of player 1's last device (`s_P1LastInput`, FORK-035), with one
  addition: whether that press was a touch tap, which SDL gives as a mouse
  press (`s_P1LastPressTouch`).
- **The grid, as before,** when the last press was a controller's, a touch
  tap or the Apple TV remote's. An Apple TV build never starts typing by
  itself, whatever is paired: typing there raises the system's keyboard,
  which is why it has no TYPE row (FORK-123).
- **The TYPE WITH KEYBOARD row stays** and still switches typing on and
  off. While typing is on a controller still walks the grid and the mouse
  still clicks its cells, as before; only the keys stop walking it. A player
  with a keyboard alone can therefore no longer walk the grid once it has
  opened, and types instead: Return is OK, Escape is BACK, Backspace
  deletes.
- **Paste:** Command+V on a Mac and Control+V elsewhere, while typing is
  on, by the key the layout calls V (`gfx_sdl2.cpp`, once a press). The
  clipboard's first line goes in as if typed (`portTextInputPaste`,
  `portOskPasteFilter`): printable ASCII only, and each character then
  meets the field's own rules, its length and, in a name, the refusal of
  `|`, `<` and a leading `#`. Nothing after a line break is taken, since a
  copied line often ends in one.
- **A pasted password** is never shown, as a typed one is not. The
  clipboard is read only on the player's paste key and never logged; the
  game's copy of it is zeroed, and so is the queue of typed characters when
  typing stops (`portTextWipe`).
- **Everything queued is taken each tick,** oldest first, up to the key
  that closes the keyboard, where one entry a tick was taken before, so a
  paste lands at once. The queue is 160 entries, from 32, longer than a
  login's 127 characters.
- **No setting.** The row is the switch.

**Input idioms:** keyboard and mouse as above. A controller and browser
touch are as they were, on the grid. Left unsupported on purpose: paste in
the browser build, whose clipboard is not SDL's to read (the phone
keyboard's own field, FORK-028, takes the browser's paste); paste on an
Apple TV, which has no clipboard; copy and cut. A press of the browser's
overlay buttons is not recorded as a press of either kind, so there the
last key, click or tap on the picture decides; typing switched on that way
leaves the grid and the Phone keyboard button working.

**Cost:** nothing is drawn or computed that was not. No triangles, draw
calls, assets or settings change, so no benchmark, gallery or late-load
audit was run.

**Sources:** [`port/include/port_osk_typing.h`](../port/include/port_osk_typing.h)
(the two rules), `port/src/input_pc.c` (the last press),
`port/src/video.c` (the queue and the paste), `port/fast3d/gfx_sdl2.cpp`
(the paste key), `src/game/front.c` (`portOskOpen`, `portOskTick`),
[`scripts/port/test_osk_typing.c`](../scripts/port/test_osk_typing.c) and
its `.sh`, named in CI's harness list.

**Validation:**

- `scripts/port/test_osk_typing.sh` (new, ROM-free, includes `video.c`):
  the start rule for a key or mouse press, a controller, a touch tap and no
  input yet; the paste filter (printable ASCII, the first line, what the
  fonts cannot draw, the field's size, an empty or missing clipboard); and
  `video.c`'s paste into the queue (in order with the key pressed after it,
  a 127-character paste whole, nothing while not typing or while the
  console is open, the queue zeroed on stop). The paste cases run on SDL's
  dummy video driver, whose clipboard is SDL's own memory, so the clipboard
  of whoever runs it is never read or written. It failed before the code
  existed, and fails again with the queue at 32 entries or without the
  wipe. It passes on the Mac (Apple clang) and in the aarch64 container
  (GCC 13.3), 64-bit; its 32-bit half runs in CI.
- On the Mac: the headless, video and RetroAchievements test trees build
  with no warning in the changed files; all 70 harnesses pass (2 skipped
  by name); `lp64_diagnostics.py gate` compiles 409, 499 and 500 files
  with none failed, and the narrowing check passes; the stand-in
  RetroAchievements server's runs pass on the rebuilt game.
- In the aarch64 container: the gate compiles the headless and video
  trees' 406 and 457 files with none failed, with no narrowing, the 3
  allowed unprototyped calls and the 24 allowed truncating casts, and
  `lp64_overlays.py check --no-defects` passes.
- Not checked: the keyboard in a window with real key presses (it needs
  the owner's screen; the start at open and the paste key are wired by
  hand to the tested parts), whether Command+V on a Mac also sends a `v`
  as text (SDL is expected to send none with Command held), Windows, a
  Steam Deck, and the browser build, whose compiler is not on this Mac;
  CI builds those.
