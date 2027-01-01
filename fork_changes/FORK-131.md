# FORK-131 — ROM setup window: drop or choose the ROM when none is found

**Status:** asked for by the owner on 2026-12-18. They called the no-ROM
error box "inconvenient" and asked whether the game could instead open "a
basic modal UI where the user can select their rom or drag and drop their
rom into it, which copies the rom into the right place and then continues
running the game"; offered a choice between buttons on the message box and
a window, they answered "Build the window". Built on branch
`claude/iron-sights-rom-modal-c6bf6a` the same day. The Windows build is
audited without a player (see Validation). The owner then tried the
window in a copy of the Windows build with an empty `Data` folder and
reported that dropping the ROM on it works; the file picker is not known
to have been tried by a person, and the Linux build has only run its
scripted window with no display. On 2026-12-18 the owner asked for "a
similar drag and drop first time experience" on the Mac, and the macOS
build got the same window that day ("macOS" below), on branch
`claude/rom-drag-drop-onboarding-14fc83`; it is audited there without a
player. The owner then started it on the Mac with an empty folder, gave
it the ROM through the window and reported "done looks good"; that run's
log shows the ROM taken and copied and the game starting, and no open
panel. In a second run the same day, on the build `main` then had, the
owner chose the ROM in the Mac's open panel, and the game started from it
as well.

**Inherited behaviour:** `romdataInit` (`port/src/romdata.c`) runs before
the game has a window. With no usable ROM it shows SDL's message box, which
names the `Data` folder, and exits with code 3. The player has to find that
folder, copy the ROM there and start the game again. The fork had already
made the message say why a file was refused (a wrong cart, a ROM still in
an archive) and given the Mac's box a Show in Finder button (FORK-093) and
the Apple TV its own words (FORK-123), but it stayed a box that ends the
game. A message box cannot take a dropped file.

**Now:** on Windows, Linux and macOS, a video build that finds no ROM opens
a small window instead, before the game's own. [The
guide](../scripts/port/rom_setup.md) has the details. In short:

- The window (720 x 470, times the display's scaling on Windows; "Iron
  Sights - Add your ROM") has a drop zone, two status lines, the buttons
  Choose File..., Open Data Folder and Quit, and the `Data` folder's path.
  It is drawn on the CPU with the game's own open fonts (FORK-051), which
  are compiled in, into an SDL window surface: no GL, and no ROM font.
- A file dropped on it, or chosen in the system's picker (Windows' own;
  zenity or kdialog on Linux through FORK-092's runner; AppKit's open panel
  on a Mac), is given to
  `romdataTryLoad` with the `Data` scan's header check, as
  `ROMSRC_SETUP` ("the ROM setup window" in the log). A refused file leaves
  the window open and says which of five things it is: an archive (by its
  first bytes: zip, 7z, rar, gzip), an N64 ROM that is not the stock (U)
  cart, not an N64 ROM, a folder, or a file that cannot be opened.
- An accepted ROM is copied into `Data` under its own name, written as
  `name.part` and renamed when whole. A file already there is never
  replaced: the copy takes `name (2).ext`, up to `(99)`. A file already in
  `Data` is used where it is. The game then plays from the copy's path and
  goes on starting; the next start finds the copy by the `Data` scan.
- When the copy fails, a warning box says so and the game plays from where
  the file is for that run, and asks again at the next start.
- Quit, Esc and the window's close button exit with code 3, as the box did.
- On Windows a file's name comes from SDL in UTF-8 and the game opens files
  by their names in the system's code page, so a name with characters
  outside it is opened by its short name, where the drive keeps one;
  otherwise the window asks for the file to be renamed.

The old message box is still there, and is what a player gets when no
window can be shown: SDL's video cannot start, its driver is `dummy` or
`offscreen`, the fonts cannot be read or the window cannot be made. An
automated run (`GE_FRAMES` or `GE_NOMSGBOX` set) gets neither, as before:
the message is logged and the game exits 3. `GE_WINDOW_HIDDEN=1` makes the
window without showing it.

Not built: the Apple TV (no folder and no file manager), the browser (its
own cart flow) and Xbox are unchanged. The CMake guard is `NOT EMSCRIPTEN
AND NOT GE_XBOX AND NOT` tvOS, and the two C files are removed from those
builds' and the headless build's sources.

**macOS** (2026-12-18). The window was first left off the Mac because it
could not be run on one that day, and FORK-093's rules ask for that first.
It is the same window from the same files, with these differences:

- The `Data` folder it copies into and names is the player's,
  `~/Library/Application Support/Iron Sights/Data` (MAC-003), or the root a
  bare executable or `GE_DATA_ROOT` gives. Open Data Folder shows it in
  Finder.
- Choose File... opens AppKit's `NSOpenPanel` through the save backup's
  type-checked message table: `portMacChooseRom` in
  [port_macos_panel.c](../port/src/port_macos_panel.c), beside
  `portMacChooseFile`, which now shares one static `choose` with it. The
  panel lists every file, because a ROM's .z64, .v64 or .n64 has no type
  macOS knows, and is given no folder, so it opens where the player last
  chose a file. Keys pressed in the panel are dropped from SDL's queue
  afterwards: the Return that chose the file would press Choose File...
  again. The save panels' behaviour is unchanged (`"json"` is still their
  one type).
- It is 720 x 470 points and asks for a Retina display's own pixels
  (`SDL_WINDOW_ALLOW_HIGHDPI`), so its picture here is 1440 x 940 and its
  text is sharp. It does not set `SDL_HINT_VIDEO_HIGHDPI_DISABLED` on a
  Mac: that hint outlasts the window and would take the Retina pixels the
  game's own window asks for by its flag (`video.c`).
- Cmd+Q and the Dock's Quit close it, as Quit does (SDL's quit request).
- When no window can be shown, the Mac's box with Show in Finder is what
  the player gets, as before.

`romdata.c` is not edited for this: its hook was already under
`GE_ROM_SETUP`, which CMake now defines for a Mac too. Nothing under
`port/fast3d/` is edited, so the change is outside the strict tier. Edits
to shared files are inside `__APPLE__` or CMake's `APPLE` branch.
[README.md](../README.md), the disk image's
[START-HERE.txt](../scripts/port/macos/START-HERE.txt), the packages'
`Data/README.txt`, [the macOS guide](../scripts/port/macos.md) and the
window's guide now describe it.

Not built for the Mac: a ROM dropped on the app's icon in the Dock or
Finder. That needs document types in the signed package's `Info.plist`,
and the owner was told it was left out.

**Changes from what the owner was told before the build**, each for a
reason found while building:

- **No gamepad in the window** (the reply had said A would open the picker
  and B quit). The window runs before the game has read its settings, and
  the game chooses SDL's controller backends from those settings before it
  starts them (`inputBackendHints`, `port/src/input_pc.c`); starting them
  unprepared can hang under Steam's overlay. A file picker cannot be worked
  with a pad either. This input is deliberately unsupported: keyboard,
  mouse and a touch screen's taps work every control, and a player with
  only a pad still reads the `Data` folder's path and can put the ROM there
  as before.
- **No `[data] rom=` written to `midas.ini` when the copy fails.**
  `midas.ini` is in the same folder as `Data`, so a `Data` that cannot be
  written means an ini that cannot be either. The ROM plays from where it
  is for that run instead.
- **No macOS**, as above.
- A zipped ROM is refused with advice to extract it; reading one from the
  archive, raised as a possible extra, was not built.

**Sources:** the feature is in files of its own:
[port_rom_setup.h](../port/include/port_rom_setup.h) (the interface and the
layout), [port_rom_setup_logic.c](../port/src/port_rom_setup_logic.c) (pure
logic: what a file is, the words, names, layout, focus),
[port_rom_setup_copy.c](../port/src/port_rom_setup_copy.c) (the copy),
[port_rom_setup_text.cpp](../port/src/port_rom_setup_text.cpp) (the open
fonts' MSDF atlases drawn into pixels),
[port_rom_setup_platform.cpp](../port/src/port_rom_setup_platform.cpp) with
[its header](../port/include/port_rom_setup_platform.h) (the picker and
Windows file names) and
[port_rom_setup.cpp](../port/src/port_rom_setup.cpp) (the window, its
events and the audit's script). `CMakeLists.txt` builds the three C++ files
as the object library `ge_rom_setup` beside `ge_save_transfer`.

Hooks in upstream-owned files, for later merges:

- `port/src/romdata.c`: an include and the static `romdataSetupOffer`,
  both under `GE_ROM_SETUP`; a block at the top of the no-ROM branch that
  calls `portRomSetupRun` and, on a loaded ROM, sets `sRomPath` and jumps
  to the existing `done:` label; one `case` in `romdataSourceName`. The
  message box below it is unedited.
- `port/include/romdata.h`: `ROMSRC_SETUP` at the end of `enum romsource`.

The window starts SDL's video subsystem for itself and stops it again, so
`gfx_sdl2.cpp`'s start finds SDL as before; nothing under `port/fast3d/`
is edited. It sets the two hints `gfx_sdl_init` sets
(`SDL_HINT_VIDEO_HIGHDPI_DISABLED`, `SDL_HINT_WINDOWS_DPI_AWARENESS`)
because Windows takes a process's DPI awareness once. It waits inside a
`PortModalScope` (FORK-020), so the stall watchdog does not read the wait
as a hung game. `README.md`, the Windows package's `START-HERE.txt` and the
packages' `Data/README.txt` (`scripts/port/release/`) now describe the
window.

It is boot-time work only: nothing is drawn or computed in a frame of play
and nothing loads later than before, so the render benchmark and the
late-load audit do not apply.

**Validation:**

All on 2026-12-18, on the branch's working tree (base `f70dbf8b`), the
Windows game a 32-bit build made by `worktree_build.py` in the worktree's
own `build_win`.

- `bash scripts/port/test_rom_setup.sh` (new, ROM-free, no display; named
  in `windows-release.yml`'s harness step): the logic and the copy, with
  `-Wall -Wextra -Werror`, pass at 32 and 64 bits in the `goldeneye`
  container. `test_harness_widths.sh` passes with it, and `test_romconv.sh`
  (the one harness that compiles `romdata.c`) passes at both widths.
- `python scripts/port/rom_setup_audit.py --rom ROM` (new; hidden, silent,
  isolated folders under `build_win/rom-setup-audit`, removed at the end):
  41 checks, all pass, in 12 seconds. Three runs in a row passed before the
  last two cases were added. It checks that the window opens and draws
  (900 x 588 here, a display at 125%); that each of the five refusals is
  logged with its own words and changes the picture; that Enter, Tab and a
  click reach Choose File..., Open Data Folder and Quit; that nothing
  reaches `Data` from a refused file; that a `GE_NOMSGBOX` run opens no
  window, logs the old message and exits 3; that an offered ROM loads, is
  copied byte for byte and is found by the next start's `Data` scan with no
  window; that a byte-swapped `.v64` is taken and its copy named
  `swapped (2).v64` beside an untouched file of that name; and that a copy
  that cannot be made is logged, leaves nothing in `Data` and the game
  still plays its frames and exits 0.
- The audit's script puts its files, keys and clicks in SDL's event queue,
  so they take the window's own event path. Two cases on Windows use no
  script at all: they start the game as a player does, find its window,
  confirm Windows has it down for dropped files (`WS_EX_ACCEPTFILES`) and
  that a hidden run's window is not shown, and post it `WM_DROPFILES` and
  `WM_CLOSE`. A dropped zip is refused and the window waits; the close
  button exits 3; a dropped ROM is copied into `Data` byte for byte, the
  window closes and the game is still running three seconds later.
- A bug the audit found and the code no longer has: the event's file name
  was read in the same expression that filled it, and the 32-bit build
  evaluated the read first, so every offered file arrived with an empty
  name. The fill is now its own statement.
- **A fault in the game that is not this change's, found on the way.** The
  audit's games at first ran with the render thread on, and now and then a
  90-frame run hung in `exit` (the main thread in an SDL exit handler,
  called from `portPumpEvents` at the frame limit, until the stall
  watchdog's dump) or ended with code 0xC0000005. The game from `main`
  before this change does the same under the audit's settings: of 14
  starts with a 90-frame limit, 1 hung and 1 crashed; of 8 with a
  1,500-frame limit, 6 hung. This build, of 12 with a 1,500-frame limit: 5
  hung and 6 crashed. With `render_thread=0` in the run's
  `midas.ini`, as the hand gallery's fixture has, 12 starts of 12 exited 0,
  and the audit sets it. The fault was then found and fixed on its own, the
  same day, as [FORK-132](FORK-132.md) (the render thread is joined before
  `exit` starts); that entry has the cause and its counts. The audit keeps
  `render_thread=0`, as FORK-132 leaves the harnesses that set it.
- With FORK-132 merged in from `main` (`5e8116d5`), the game was built
  again and the audit run again with the ROM: all 41 checks pass.
- The 64-bit gate in the `goldeneye` container: `lp64_diagnostics.py gate`
  compiled 401, 451 and 449 files in the headless, video and MinGW x64
  trees with 0 failed; `narrowing --check`, `unprototyped --check` (3
  calls, all allowed, as before) and `lp64_pointer_types.py check` pass.
  On the host, `lp64_casts.py check` (24, all allowed) and
  `lp64_overlays.py check --no-defects` (1,662 sites, all reviewed) pass.
- Linux: the 64-bit video tree built and linked the whole game in the
  container, and `rom_setup_audit.py --video-driver dummy` ran its scripted
  cases there (15 checks, all pass): the window drew at 720 x 470 with the
  same text, and the refusals, keys and the click behaved as on Windows.
  The container has no display, so on Linux nothing has been seen on a
  screen, no file has been dropped by a desktop, and zenity and kdialog
  have not been opened from this window. The i686 Linux build was not
  built.
- `hand_gallery.py generate` with the worktree's game, before and again
  after FORK-132 was merged in: 0 changed image cells both times; `verify`
  passes. `bright-builds-check.ts all`,
  `settings_placement.py`, `settings_reset.py`, `perf_markers.py`,
  `whats_new.py` and `fork_inventory.py` pass.
- By the owner, on Windows: a ROM dragged onto the window was taken and
  the game started, as they reported.
- Not checked: Windows' file picker by a person, a file whose name is
  outside the system's code page, the copy-failure
  warning box, any Linux desktop, and the Steam Deck.

For macOS, on 2026-12-18, on the branch's working tree (base `841b013c`),
on the owner's Mac (Apple Silicon, macOS 27.2, a Retina display, Homebrew's
SDL 2.32.10), every run hidden:

- `build/mac/video` was configured from fresh (its cache named an SDK that
  an Xcode update had removed) and built, and `build/mac/headless` built:
  `OK: 702 weak references, 0 strong` and `705`. The gate compiled 445 and
  404 files with 0 failed, and `narrowing --check` reports 33 narrowings in
  19 files, all allowed, on both.
- `python3 scripts/port/rom_setup_audit.py --rom ROM`, which now runs on a
  Mac (each run's root, `HOME` and icon cache its own folder, a background
  app): 32 checks, all pass, in about 4 seconds; three runs in a row
  passed. The pictures are 1440 x 940 and one was looked at: the title,
  the drop zone, a refusal's two lines, the three buttons with the focus
  on Choose File... and the folder's path, all sharp. An offered ROM
  loaded, was copied byte for byte, and the game then made its own window
  and played its 90 frames (so SDL's video starts a second time on a
  Mac); the next start found the copy with no window. The new case
  `live-quit` starts the game with no script, sees the window wait, and
  `SIGTERM` (SDL's quit request, as Cmd+Q sends) exits 3.
- A fault in the audit, not the game, found on the way: its `copy-fails`
  case took the copy's working name with an empty folder, and on macOS and
  Linux `remove()` takes an empty folder away, so the copy went through.
  The case now puts a file in that folder. It had never run off Windows
  (the Linux run was the display-less one, which loads no ROM).
- `bash scripts/port/test_rom_setup.sh` and `test_macos_host.sh` pass (the
  panel's table still matches AppKit), and
  `macos_platform.py check ... --rom ROM` passes its 14 cases in 93
  seconds; case (e), the no-ROM message of an automated run, is unchanged.
- The Linux gate in the aarch64 container: 401 and 451 files compiled, 0
  failed; 0 narrowings; 3 unprototyped calls, all allowed; 121
  pointer-only types as pinned. On the host, `lp64_casts.py check` (24,
  all allowed), `lp64_overlays.py check --no-defects` (1,662 sites, all
  reviewed) and `test_harness_widths.sh` pass.
- The 32-bit Windows program, `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data; .buildid differs` (two builds of 65
  seconds each in the `goldeneye` container).
- `bash scripts/port/macos_harnesses.sh`: 63 passed, 2 skipped by name, 0
  failed. `test_package_macos.py` passes its 70 tests with the new
  START-HERE text. `test_distribution.py` passes 38 of its 40 with 1
  skipped; the other compiles a test with `gcc -m32`, which this Mac's
  compiler cannot do. `bright-builds-check.ts all`, `perf_markers.py`,
  `whats_new.py` and `fork_inventory.py` pass.
- `WHATS_NEW.md`: the day's line for this entry now names macOS beside
  Windows and Linux, as one feature's commits in a day share a line.
- The gallery is left pending in its deferred tier (this clone sets
  `midas.galleryDefer`; `hand_gallery.py verify --allow-pending` passes):
  the change touches `CMakeLists.txt` and files under `port/` that draw no
  hand, arm or weapon, and none in the strict tier.
- By the owner, on the Mac, the same day: the game started by hand, shown,
  with an empty root of its own (`GE_DATA_ROOT`), after a list of five
  things to try (the window in front with the pointer shown, a refused
  file, Choose File... and Cancel, Open Data Folder, the ROM dragged from
  Finder). They reported "done looks good". The run's log has `ge: rom
  setup: window open`, the ROM loaded from its place in another folder as
  "(the ROM setup window)" and `kept as` its copy in the root's `Data`.
  The game then made its own window in the system's fullscreen with a 3456
  x 2168 drawable on the 1728 x 1117 display, so the game keeps its Retina
  pixels after the setup window; it prepared its weapon icons, played
  about 1,200 frames and closed, its render thread joined. That log has no
  `ge: mac panel:` line and no refusal, so the file was not chosen in the
  panel and no file was refused in that run.
- By the owner again, the same day, with the game built from `main` at
  `bfb06edf` and a fresh empty root: the log has `ge: mac panel: rom panel
  opening (pointer was shown)` and `rom panel closed: a file chosen`, once
  each, then the ROM loaded as "(the ROM setup window)" and `kept as` its
  copy. The panel opened once, so the key that chose the file did not
  press Choose File... again. The game then made its fullscreen window at
  the display's Retina pixels as before, played about 1,440 frames and
  closed. Asked afterwards whether Choose File... had been tried on the
  Mac's window, the owner answered "Yes, it worked".
- Not checked on a Mac: a refused file on a screen, Cancel in the open
  panel, a ROM in Desktop, Documents or Downloads (macOS may ask once
  whether the game may read it; the owner's ROM is in neither), and the
  copy-failure box. Open Data Folder logs nothing, so the logs cannot say
  whether it was pressed. The window itself is never fullscreen.

Since upstream 1.1.0 (FORK-148, UPS-002 Tasks 9 and 10) the window
is on SDL3: window events are read as a range, a drop's text is no longer
freed by the window, the display's content scale replaces the DPI query, and
the surface is made with `SDL_CreateSurface`. On Windows SDL3 takes dropped
files through an OLE drop target, so `rom_setup_audit.py` accepts that window
property or `WS_EX_ACCEPTFILES`; a posted `WM_DROPFILES` is still read. The
audit passes in every case, hidden, on this machine. The Mac's and Linux's
branches of `port_rom_setup_platform.cpp` were moved by reading and not
compiled. The text above describes the game before it.
