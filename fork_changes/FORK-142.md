# FORK-142 — On-screen keyboard: a real keyboard types straight away, and paste

**Status:** implemented on 2026-12-23 at the owner's request, made while
logging in to RetroAchievements on a Mac ([FORK-136](FORK-136.md)), with the
owner's choice of when typing starts (by key or mouse, over always on a
desktop) and approval of paste. Built and checked on the Mac and in the
aarch64 and i686 Linux containers. A fresh review of the first commit
found seven faults, five of them older behaviour that typing by default
made everyone's; they are fixed and marked "from the review" below. The
session that wrote it could not press real keys in a window; its first
use was the owner's RetroAchievements login on the Mac (2026-12-24),
where the owner reported that typing and paste both worked. Windows and
the browser build were not built locally; CI's release and browser runs
at 171397da built them and passed.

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
- **Not on a Steam Deck** (from the review): SDL answers the start of
  typing there by opening Steam's keyboard over the game, and a Deck's
  screen and trackpads may arrive as a mouse. Where the `SteamDeck`
  variable is 1 the keyboard opens on its grid, as before, and the TYPE
  row raises Steam's keyboard when the player asks.
- **The grid, as before,** when the last press was a controller's, a touch
  tap or the Apple TV remote's. An Apple TV build never starts typing by
  itself, whatever is paired: typing there raises the system's keyboard,
  which is why it has no TYPE row (FORK-123).
- **The TYPE WITH KEYBOARD row stays** and still switches typing on and
  off. While typing is on a controller still walks the grid and the mouse
  still clicks its cells, as before; only the keys stop walking it. A player
  with a keyboard alone can therefore no longer walk the grid once it has
  opened, and types instead: Return is OK, Escape is BACK, Backspace
  deletes. A device that sends keys without being a keyboard to type on
  (an arcade encoder, a key-mapping tool) is in the same place with no
  letters to type: it needs a mouse or a controller to reach the grid.
  The review proposed that an arrow key switch typing off; it is not
  built, since it would also catch a typist's arrow pressed by habit
  (owner decision, 2026-12-24: left as it is).
- **The CAPS button stays the grid's** (from the review). With typing on,
  each tick had set it from the real Shift and Caps Lock, so a mouse
  player's picks came out in small letters and the button did nothing.
  Now the real keys set it only when Shift or Caps Lock moves or a
  character is typed (`portOskCapsFollow`), which still lights CAPS for
  Caps Lock over a masked field.
- **The grave key is text while typing** (from the review,
  `portOskGraveIsText`). It opened the tilde console over the keyboard on
  every layout but those where it types a letter or digit, so a password
  with a backtick or a tilde opened the console and the rest of it was
  typed there in plain sight and kept in its history. An open console
  still closes on the key.
- **Paste:** Command+V on a Mac and Control+V elsewhere, while typing is
  on, by the key the layout calls V (`portOskPasteKey`, once a press, and
  not with Alt held, which with Control is AltGr to Windows). The
  clipboard's first line goes in as if typed (`portTextInputPaste`,
  `portOskPasteFilter`): printable ASCII only, and each character then
  meets the field's own rules, its length and, in a name, the refusal of
  `|`, `<` and a leading `#`. Nothing after a line break is taken, since a
  copied line often ends in one.
- **A pasted password** is never shown, as a typed one is not. Nothing a
  real key does shows a masked character (from the review: a typed
  Backspace within a second of a grid pick uncovered the character before
  it, and a pick on a full field showed the last one). The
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
its `.sh`, named in CI's harness list. `port/src/input_pc.c` also has the
grave key's rule and the Steam Deck's.

**Validation:**

- `scripts/port/test_osk_typing.sh` (new, ROM-free, includes `video.c`):
  the start rule for a key or mouse press, a controller, a touch tap, no
  input yet and a Steam Deck; which characters a name and a login field
  take; the CAPS rule; the grave key's rule; the paste key (each
  platform's modifier, a repeat, Alt held, another key); the paste filter (printable ASCII, the first line, what the
  fonts cannot draw, the field's size, an empty or missing clipboard); and
  `video.c`'s paste into the queue (in order with the key pressed after it,
  a 127-character paste whole, nothing while not typing or while the
  console is open, the queue zeroed on stop). The paste cases run on SDL's
  dummy video driver, whose clipboard is SDL's own memory, so the clipboard
  of whoever runs it is never read or written. It failed before the code
  existed, and fails again with the queue at 32 entries, without the
  queue's wipe, or with a paste taken while not typing (the review found
  that last case could not fail as first written). It passes on the Mac
  (Apple clang) and in the aarch64 container (GCC 13.3) at 64 bits, and at
  32 and 64 bits in the i686 video image with its own SDL2. CI's runner
  has no 32-bit SDL2 and skips the 32-bit half by name, as it does
  `test_start_input`'s.
- Not covered by it: `portOskOpen` and `portOskTick` themselves
  (`front.c` is in no harness), the pump's call of the paste key, the
  last-press bookkeeping in `input_pc.c`, and the wipes of the clipboard's
  copy. Those are a few lines each that call the tested rules, read by
  the author and the reviewer.
- On the Mac: the headless, video and RetroAchievements test trees build
  with no warning in the changed files; all 70 harnesses pass (2 skipped
  by name); `lp64_diagnostics.py gate` compiles 409, 499 and 500 files
  with none failed, and the narrowing check passes; the stand-in
  RetroAchievements server's runs pass on the rebuilt game. These are
  the runs made after the review's fixes and the rebase onto `main`.
- In the aarch64 container: the gate compiles the headless and video
  trees' 406 and 457 files with none failed, with no narrowing, the 3
  allowed unprototyped calls and the 24 allowed truncating casts, and
  `lp64_overlays.py check --no-defects` passes (1,668 sites; it had
  refused that cast).
- The owner's login on the Mac (2026-12-24, fullscreen, the name and
  the masked password): typing and paste both worked, in the owner's
  words. Nothing more was reported, a `v` typed by Command+V included
  (SDL is expected to send none with Command held).
- Not checked by a person: Windows, a Steam Deck and the browser build.
  CI's release and browser runs at 171397da built the Windows and
  browser games and passed, the browser's touch audits among them.
- Known and left: on a layout whose V key is not a Latin letter
  (Cyrillic, Greek) the paste key is not found, and such a keyboard types
  no ASCII either; a player who switched typing off gets it back on the
  next keyboard that opens (a login's password after its username, a
  refused name); a clipboard that begins with a line break pastes
  nothing, and a trailing space is kept; whether reading the clipboard
  can stall under X11 when its owner does not answer was not measured.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Tasks 4 to 6, 2026-12-28)
`test_osk_typing.sh` builds against SDL3 and upstream 1.1.0's files: the
driver includes `port/src/video_text.c`, where upstream moved the text
queue out of `video.c`. SDL3's text input belongs to a window, where SDL2's
was global, and `portTextInputPushKey` queues a key only while
`SDL_TextInputActive` says so for the game's window, so the driver makes a
hidden window on SDL's dummy video driver and asserts that typing is active
on it. No case was dropped; the paste cases still use the dummy driver's
own clipboard. It passes at 32 and 64 bits in the branch's image (GCC 13;
not run under clang). The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31) there is
one on-screen keyboard, upstream's `port/src/menu_osk.c`, which had taken in
most of this. The fork's additions are put back on it: typing without
pressing Type With Keyboard first, paste, and the account's fields
(FORK-136). Upstream draws the cursor over an open keyboard and lets the
mouse alone move it, where `main` hides it.
