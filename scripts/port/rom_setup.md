# The ROM setup window (FORK-131)

When the game starts and finds no usable ROM, the Windows, Linux and macOS
builds open a small window instead of an error box. The player drops their ROM on
it, or chooses it in the system's file picker; the game checks the file,
copies it into its `Data` folder and goes on starting. The inventory entry
is [FORK-131](../../fork_changes/FORK-131.md).

## What the player sees

A 720 x 470 window (times the display's scaling on Windows; 720 x 470
points on a Mac, drawn at a Retina display's own pixels), titled
"Iron Sights - Add your ROM", drawn with the game's own open fonts:

- a drop zone: "Drop your ROM file here";
- two lines that say what happened to the last file given;
- three buttons: **Choose File...**, **Open Data Folder** and **Quit**;
- the full path of the `Data` folder.

| Input | Does |
| --- | --- |
| A file dropped on the window | Offers that file |
| Mouse, or a tap on a touch screen | Presses the button under it |
| Tab, Shift+Tab, Left, Right | Moves the focus between the buttons |
| Enter, Space | Presses the focused button (Choose File... at first) |
| Esc, the window's close button, Cmd+Q on a Mac | Quits |
| Gamepad | Nothing: see "Why no gamepad" |

**Choose File...** opens the system's own picker: Windows' dialog, zenity
or kdialog on Linux, and AppKit's open panel on a Mac. The Mac's panel
lists every file, since a ROM's .z64, .v64 or .n64 has no type macOS knows,
and opens where the player last chose a file. On a Mac the `Data` folder is
in the player's folder, `~/Library/Application Support/Iron Sights/Data`,
and **Open Data Folder** shows it in Finder.

A file is held to the same test as a file found in `Data`: its byte order
(.z64, .v64 or .n64) and the stock GoldenEye 007 (U) header. A refused file
leaves the window open and says why:

| The file | The window says it |
| --- | --- |
| Starts as a zip, 7z, rar or gzip file | is an archive: extract the ROM from it first |
| Is an N64 ROM, but not the stock cart | is not the stock GoldenEye 007 (U) cartridge |
| Is anything else | is not a Nintendo 64 ROM |
| Is a folder | is a folder |
| Cannot be opened | could not be opened |

## What happens to an accepted ROM

- It is copied into `Data` under its own name. A file already there with
  that name is never replaced: the copy becomes `name (2).z64`, then
  `name (3).z64`. The copy is written as `name.part` and renamed when whole.
- A file that is already in `Data` is used where it is.
- The game plays from the copy, and the next start finds it by the ordinary
  `Data` scan, with no window.
- When the copy cannot be made (a `Data` folder that cannot be written, a
  full drive), a box says so and the game plays from where the file is. It
  asks again at the next start. Nothing is written to `midas.ini`: it lives
  in the same folder as `Data`, so it could not be written either.

## When the window does not open

- A ROM was given another way: `GE_ROM`, the program's first argument,
  `[data] rom=` in `midas.ini`, or a file in `Data`.
- An automated run: with `GE_FRAMES` or `GE_NOMSGBOX` set the game logs the
  old message and exits 3, as before. A harness must never wait on a window.
- No window can be shown (SDL's video cannot start, its driver is `dummy`
  or `offscreen`, the fonts cannot be read): the old message box is shown.
- Apple TV, the browser and Xbox builds do not have the window. A Mac whose
  window cannot be shown keeps its box with Show in Finder.

Quitting the window exits with code 3, the code the message box always had.

## Why no gamepad

The window runs before the game has read its settings. The game picks SDL's
controller backends from those settings before it starts them
(`inputBackendHints` in `port/src/input_pc.c`), and starting them unprepared
can hang under Steam's overlay. A file picker cannot be worked with a pad
either. A player with only a pad still reads the `Data` folder's path in the
window and can put the ROM there, as before. On a Steam Deck the touch
screen and the trackpad's pointer work the buttons.

## Source

| File | Holds |
| --- | --- |
| `port/include/port_rom_setup.h` | The interface, and the window's layout in its own units |
| `port/src/port_rom_setup_logic.c` | Pure logic: what a file is, the words, names, layout, focus |
| `port/src/port_rom_setup_copy.c` | The copy into `Data` |
| `port/src/port_rom_setup_text.cpp` | The open fonts drawn into pixels on the CPU |
| `port/src/port_rom_setup_platform.cpp` | The file picker, and Windows file names |
| `port/src/port_macos_panel.c` | `portMacChooseRom`: the Mac's open panel, listing every file |
| `port/src/port_rom_setup.cpp` | The window, its drawing, events and script |
| `port/src/romdata.c` | The hook: `portRomSetupRun` before the old message |

The window starts SDL's video for itself and stops it again, so the game's
own start finds SDL as it always has. It asks for the same DPI awareness as
the game does, because Windows takes a process's awareness once. On a Mac
it sets no hint: the game asks for a Retina display's pixels by its own
window's flag, and SDL's hint against them would outlast this window. The
window asks for them the same way, so its text is sharp.

## Checks

```
bash scripts/port/test_rom_setup.sh
python scripts/port/rom_setup_audit.py
python scripts/port/rom_setup_audit.py --rom PATH --keep
python3 scripts/port/rom_setup_audit.py --rom PATH        # on a Mac
```

`test_rom_setup.sh` needs no ROM and no display. It tests the logic and the
copy at 32 and 64 bits.

`rom_setup_audit.py` runs a built game (this checkout's `build_win` one, or
`--exe`) in folders of its own under `build_win/rom-setup-audit`, hidden and
silent. It removes its copies of the game and of the ROM always, and the
folder too unless `--keep`. With `--rom` (or `GE_ROM`, or `baserom.u.z64` in
the repository root) it also loads a ROM. All of it takes about 12 seconds.

On a Mac it runs `build/mac/video/IronSights` in folders under
`build/mac/rom-setup-audit`. Each run's root (`GE_DATA_ROOT`), `HOME` and
icon cache are its own folder, so the player's folder is never read or
written, and a hidden run is a background app with no Dock icon. It takes
about 4 seconds there.

Its games run with `render_thread=0`, as the hand gallery's do. It was set
when a game ended by its frame limit with the render thread on often hung
or crashed in exit; [FORK-132](../../fork_changes/FORK-132.md) fixed that,
and the line stays.

It drives the window in two ways:

- **A script.** `GE_ROMSETUP_SCRIPT` holds commands separated by `;`. Each
  is put in SDL's event queue, so the window takes it as it takes a
  player's. A script never opens the picker or the folder, and the window
  closes when its commands run out.

  | Command | Does |
  | --- | --- |
  | `shot=FILE.bmp` | Saves the window's picture |
  | `offer=PATH` | Gives it a file, as a drop does |
  | `key=NAME` | tab, backtab, left, right, enter, space or escape |
  | `click=X,Y` | Presses and releases the mouse, in the window's 720 x 470 units |
  | `quit` | Closes it |

- **Windows' own messages** (Windows only). Two cases start the game with
  no script, as a player does, find its window and post it `WM_DROPFILES`
  and `WM_CLOSE`. This runs the path a real drop takes from Windows through
  SDL to the window.

- **A request to quit** (macOS only). One case starts the game with no
  script, waits for the window, checks that it is still waiting, and sends
  the game `SIGTERM`, which SDL turns into the quit request Cmd+Q and the
  Dock's Quit send. The game exits 3. No check drops a file on a Mac's
  window: macOS has no message a script can post for that.

`--video-driver dummy` runs the scripted cases that need no ROM on a machine
with no display, such as the build container.

Not driven by any check, and so wanting a person after a change to them:
the drag itself from a file manager, and the system's file picker.
