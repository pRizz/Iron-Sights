# FORK-122 — Key names SDL gives per platform read as the same key on every build

**Status:** implemented in two steps. On 2026-12-06, at the owner's
request, the Windows builds learned to read their own names for the
Application and Windows keys (the laptop's check for MAC-003 had found
them lost, FORK-093, "The laptop's session for MAC-003"). On 2026-12-07
that reader and macOS's (FORK-093, MAC-003 Task 10) became one table that
every build with a keyboard asks: Windows 32-bit and x64, Linux, the
browser and macOS. The second step is on a branch for the owner's review,
since it changes shipped Windows and Linux builds; nobody has pressed the
keys on a bind screen for either step: see Validation.

**Inherited behaviour:** Project Midas keeps a keyboard bind as the name
SDL gives the key (`SDL_GetScancodeName`), in `Data/Devices/kbm.gedevice`,
and reads the names back with `SDL_GetScancodeFromName` in
`videoLoadConfig`, which runs before SDL's video starts (its own comment:
"needs no SDL init - scancode names are static"). They are not static.
SDL 2 keeps one table of names (`src/events/SDL_keyboard.c`), and a video
driver renames keys in it as it starts (`SDL_SetScancodeName`). Read from
the sources of 2.30.11 (the Windows and Linux builds' SDL) and 2.32.10
(the browser's and the Mac's), which are alike in every line named here:

| key (scancode) | before video, any platform | after video |
|---|---|---|
| Application, the context menu key (101) | `Application` | `Menu` on Windows (`SDL_windowskeyboard.c`) and on Linux under X11 and Wayland (`SDL_x11keyboard.c`, `SDL_waylandkeyboard.c`) |
| SDL's separate Menu key (118) | `Menu` | `Menu` |
| Alt (226, 230) | `Left Alt`, `Right Alt` | `Left Option`, `Right Option` on a Mac (`SDL_cocoakeyboard.m`) |
| GUI (227, 231) | `Left GUI`, `Right GUI` | `Left Windows`, `Right Windows` on Windows; `Left Command`, `Right Command` on a Mac |

Those are all of SDL 2's renames: the four drivers' calls above are its
only uses of `SDL_SetScancodeName`. Emscripten's driver, and Linux's
dummy and KMSDRM drivers, rename nothing. `SDL_GetScancodeFromName`
returns the first key whose name matches, in any case, so once
Application is called `Menu` that name reads as 101, before 118.
Measured: Windows' column with the game's `SDL2.dll` 2.30.11 (the
laptop, 2026-12-06); the Mac's with Homebrew's 2.32.10, where 101 stays
`Application` and 118 `Menu` after video (2026-12-07, no window made);
Linux's dummy driver in the x86_64 container (its SDL 2.30.0 renames
nothing). The X11 and Wayland renames are read from the source and were
not run: the containers have no X server.

So a bind was written under one name and read under another:

- **Windows.** `Left Windows` and `Right Windows` were no key at the next
  start (`ge: midas.ini: unknown key name "Left Windows" for <control>`,
  and the bind was gone), and `Menu` was scancode 118: kept in name,
  never fired, nothing in the log.
- **Linux under X11 or Wayland.** The Application key's `Menu` came back
  as 118 in the same silent way. Found on 2026-12-07 in SDL's source; no
  earlier record names it.
- **A Mac.** `Left Option` and `Left Command` were unknown at the next
  start until MAC-003 read them there.
- **Between platforms.** Windows and Linux did not read a Mac's four
  names, Linux did not read `Left Windows`, and a Mac read a Windows
  file's `Menu` as 118.

The baseline (`adfbbf8`) has the same read and the same order, so this is
upstream's behaviour, found here; no fork change caused it.

**Now:** the bind reader asks `portKeyName` before it asks SDL, on every
build with a keyboard. It gives, in any case:

| names | key |
|---|---|
| `Left Alt`, `Left Option` | 226 |
| `Right Alt`, `Right Option` | 230 |
| `Left GUI`, `Left Windows`, `Left Command` | 227 |
| `Right GUI`, `Right Windows`, `Right Command` | 231 |
| `Application`, `Menu` | 101 |

and 0 for every other name, which SDL then reads as before. The table is
every name SDL has for those five keys on any platform, before or after
its video starts, so each reads as the same physical key on every build
and whenever it is read: at the start, and by the console's `set` once
video is up. Nothing in it depends on the platform.

- Names are still written as SDL gives them; only the reading changed. The
  bind screen shows the same names as before.
- A name SDL knew and read rightly reads as it did. The one name whose
  meaning changes is `Menu`, below. `test_start_input.c` checks every
  other name SDL has against SDL's own read.
- No setting, and nothing in `midas.ini`: the binds are in the keyboard's
  record.
- The Xbox build has no keyboard and does not compile the hook.

**`Menu`, platform by platform.** Which key a file's `Menu` most plausibly
means, from what each platform's SDL can write and which keys it can
receive (`src/events/scancodes_*.h`, `SDL_emscriptenevents.c`,
`SDL_keysym_to_scancode.c`):

| platform | writes the Application key as | can a keyboard send 118? | a file's `Menu` read as, before and now |
|---|---|---|---|
| Windows | `Menu` | no: `scancodes_windows.h` has no entry for it | 118 at the start until 2026-12-06, 101 since; unchanged by the second step |
| macOS | `Application` | no: nor has `scancodes_darwin.h` | 118, now 101 |
| the browser | `Application` | no: the driver gives `ContextMenu` as 101 and nothing as 118 | 118, now 101 |
| Linux, X11 and Wayland | `Menu` | yes: the kernel's `KEY_MENU` (139; X's `XF86MenuKB`), a key of some multimedia keyboards and remotes. The PC context menu key is `KEY_COMPOSE` (127; X's `Menu`), which is 101 | 118 at the start and 101 from the console, now 101 |

- On Windows, a Mac and in the browser nothing is lost: no keyboard there
  sends 118, so no bind made there means it. A Mac and the browser never
  write `Menu` themselves; one in their file came from Windows or Linux,
  where it is the Application key (always on Windows, nearly always on
  Linux).
- **On Linux the name is ambiguous, and the reader takes the common
  key (owner decision, 2026-12-07: "Keep it", asked whether to keep
  reading `Menu` as the Application key on Linux at the cost of
  `KEY_MENU` binds).** Under X11 and Wayland both keys are written `Menu`. Read as 118,
  as until now, the context menu key of every full-size PC keyboard lost
  its bind at each start, as on Windows. Read as 101, a bind to
  `KEY_MENU` comes back as the Application key instead. **That is this
  change's price and the one place a file a platform wrote itself reads
  otherwise than it did:** a Linux player who had bound a multimedia
  keyboard's Menu key finds the bind on the Application key after
  updating, and cannot keep a bind to that key across a restart.
  Reading cannot tell the two apart. Writing 118 under a name of its own
  (a row in `sSepKeyNames`, as for the comma key) would, on every
  platform; that changes what the game writes and was left out of this
  change, which only reads.
- A Linux game under a driver that renames nothing (dummy, KMSDRM)
  writes the Application key as `Application` and 118 as `Menu`; its
  `Menu` is now read as 101 too. Which driver a packaged game runs under
  on each desktop was not looked at.

**Shared hooks, for a later merge:** one `#ifndef GE_XBOX` block in
`videoParseBindValue`, just before upstream's `SDL_GetScancodeFromName`
call, and one include at the top of `port/src/video.c`. The block replaced
the first step's `_WIN32` block in the same place and FORK-093's
`__APPLE__` block after SDL's call. `portMacModifierKey` is removed from
`port/src/port_macos.c` and `port/include/port_macos.h`;
`portWindowsKeyName` is renamed `portKeyName`.

**Sources:** [`port/src/port_key_names.c`](../port/src/port_key_names.c)
and [`port/include/port_key_names.h`](../port/include/port_key_names.h)
(the table; no SDL, so a harness builds the file alone);
`videoParseBindValue` in [`port/src/video.c`](../port/src/video.c) (the
hook, with compile-time checks that SDL's scancodes are the table's
numbers); [`scripts/port/test_key_names.sh`](../scripts/port/test_key_names.sh)
and [`.c`](../scripts/port/test_key_names.c);
[`scripts/port/test_start_input.c`](../scripts/port/test_start_input.c)
(the reader itself, with the host's SDL);
[`scripts/port/test_macos_keys.c`](../scripts/port/test_macos_keys.c)
(the Mac's ten names, now through `portKeyName`);
[`tools/midas_ini_help.txt`](../tools/midas_ini_help.txt) (the names a
player may type).

**Validation (2026-12-07, the second step, on the owner's Mac and its
containers):**

- `test_key_names.c` holds SDL's names as a model, per platform, before
  and after video, and reads the bind lines each platform writes for the
  five keys on every other platform at both moments: a Mac's on Windows
  and Linux, Windows' on a Mac and Linux, Linux's on Windows and a Mac,
  the browser's both ways, and each platform's own at its next start;
  then every name of the table, every name of the model against the
  table, the case, and nine names it must leave to SDL, `NULL` among
  them. Against the first step's reader it failed at the first direction,
  `reads(MACOS, WINDOWS)`. `PASS` at 32 and 64 bits in the x86_64
  container and at 64 bits on the Mac. The table has no platform in it,
  so those runs test what the Windows builds compile; no harness runs on
  a Windows host.
- `test_start_input.sh` compiles `video.c` and now links the table: its
  own reader, with the host's SDL before video, reads the lines Windows,
  a Mac and Linux write as keys 226, 230, 227, 231 and 101, and reads
  every one of SDL's names (but the two with a comma, the two fixed keys
  and 118's) as SDL does. `PASS` at 64 bits on the Mac (SDL 2.32.10) and
  in the x86_64 container (SDL 2.30.0; its 32-bit half is skipped there
  as before, for want of i386 SDL2 headers). Before the table was linked
  it failed to link on the Mac.
- CI runs both harnesses on Linux in `windows-release.yml`'s tests job and
  on macOS through `macos_harnesses.sh`; `test_harness_widths.sh` passes.
- The Mac: both trees build, `OK: 705 weak references, 0 strong`
  (headless) and `OK: 702` (video); the gate `394` and `428 files
  compiled, 0 failed`; `OK: 33 narrowings in 19 files, all allowed` on
  each. `test_macos_host: PASS (64-bit)`, with `test_macos_keys.c`, and
  `macos_harnesses: 54 passed, 2 skipped by name, 0 failed`. The platform
  check on the video build, every run hidden, from a work folder whose
  path has a space: `macos_platform: OK (14 checks)`, among them case
  (k), a `midas.ini` from Windows with a Mac's bind line beside
  Windows'.
- The 64-bit gate: in the aarch64 container (GCC 13.3), `392` and `435
  files compiled, 0 failed` (gate, gate-video), `OK: 0 narrowings in 0
  files, all allowed`, `OK: 3 unprototyped calls in 3 files, all
  allowed`, `OK: 121 pointer-only types`. On the host: `OK: 24
  truncating casts in 11 files, all allowed` and `OK: 1661 sites, all
  reviewed`. **The MinGW x64 tree (`gate-mingw`), which compiles the hook
  for Windows x64, was not gated:** this Mac's container images have no
  `x86_64-w64-mingw32-gcc`. CI's tests job gates it.
- The 32-bit Windows program, `compare_win32.py commits main WORKTREE`:
  the two differ, as they must, and only where this change is. Of the
  401 objects each build compiles, 398 are the same byte for byte.
  `port_key_names.c.obj`: its one function has its new name
  (`portWindowsKeyName` to `portKeyName`) and loops over twelve rows
  where it looped over six, and its `.rdata`, the table and its names,
  is 0x100 bytes where it was 0x80. `video.c.obj`: one of its 157
  functions differs, `videoParseBindValue`, in one line, the name of the
  function it calls; Windows already asked the table before SDL.
  `port_whats_new.c.obj`: the list the game shows has today's
  `WHATS_NEW.md` line (FORK-117). In the linked program `.rdata` is 0x160
  bytes larger, which moves what follows it: the other differing bytes of
  `.text`, `.data` and `.reloc` are addresses. So Windows' own reading is
  what the first step made it but for the names it now also reads:
  `Left Alt` and `Right Alt` (from the table, as SDL read them) and a
  Mac's four.
- The hand gallery was not regenerated: `video.c` is one of its rendering
  inputs outside the strict tier, this clone defers (`midas.galleryDefer`)
  and the Mac cannot render it. `hand_gallery.py verify --allow-pending`:
  `Gallery pending: strict inputs fresh; deferred inputs changed since
  the last render.` The first step's regeneration of the same function
  changed no image cell.
- **Not checked, and only a person can:** binding the Application key and
  a Windows key on a real Windows keyboard, restarting, and finding both
  binds working; the same for Option and Command on a Mac; the
  Application key on Linux under X11 or Wayland, which is where SDL's
  rename there would first be seen running. That each platform's SDL
  gives those keys scancodes 101, 226, 227, 230 and 231 is SDL's own
  tables. Whether Windows lets a game hold the Windows key without
  opening the Start menu was not looked at.
- No benchmark or late-load audit: the reader runs when the binds are
  loaded and when the console sets one, never in a frame.

**Validation (2026-12-06, the first step, on the laptop):**

- The game, the 32-bit Windows build from the worktree's own `build_win`,
  run hidden and silent for 200 frames from a folder of its own with
  `l=Menu`, `b=Application`, `dpad_up=Left Windows`, `dpad_down=Right
  Windows` and `dpad_left=Left GUI` written into `kbm.gedevice`: no
  `unknown key name` line. The build before the change logged the line for
  `Left Windows` and for `Right Windows` from a file with the same five
  names.
- `test_key_names.sh` passed at 32 and 64 bits in the x86_64 container
  with the six names of that step; the gate, `392`, `435` and `433 files
  compiled, 0 failed` (gate, gate-video and gate-mingw).
- The hand gallery was regenerated: 108 cases verified in each of two
  passes, `Changed image cells: 0`.

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 4 to 6, 2026-12-28)
`test_start_input.sh` builds against SDL3 and upstream 1.1.0's files: the
driver includes `port/src/video_kbm.c`, where upstream moved the key
bindings out of `video.c`, the keyboard state is SDL3's `bool` array of
`SDL_SCANCODE_COUNT` keys, and one stand-in gives the console key its
default. SDL 3.4.18 names 247 keys, each of which still reads back as its
own key, `Return` is still the name of two of them, and Menu is still
apart from Application, so every case holds as written. It passes at 32
and 64 bits in the branch's image (GCC 13; not run under clang). The text
above describes the game before it.
