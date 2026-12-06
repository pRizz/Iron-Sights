# FORK-122 — Windows reads its own names for the Application and Windows keys

**Status:** implemented on 2026-12-06 at the owner's request, the day the
laptop's check for MAC-003 found the defect (FORK-093, "The laptop's
session for MAC-003"). Windows builds only, 32-bit and x64; no other build
calls the new code. The two keys were not pressed on the bind screen: see
Validation.

**Inherited behaviour:** Project Midas keeps a keyboard bind as the name
SDL gives the key (`SDL_GetScancodeName`), in `Data/Devices/kbm.gedevice`,
and reads the names back with `SDL_GetScancodeFromName` in
`videoLoadConfig`, which runs before SDL's video starts (its own comment:
"needs no SDL init - scancode names are static"). On Windows they are not
static. SDL 2.30.11, the build's own `SDL2.dll`, measured on 2026-12-06:

| scancode | before video | after video |
|---|---|---|
| 101, the Application (context menu) key | `Application` | `Menu` |
| 118, SDL's separate Menu key | `Menu` | `Menu` |
| 227 and 231, the Windows keys | `Left GUI`, `Right GUI` | `Left Windows`, `Right Windows` |

So a bind made on the bind screen, which runs after video, was written as
`Menu`, `Left Windows` or `Right Windows`, and at the next start:

- `Left Windows` and `Right Windows` were no key: the game logged `ge:
  midas.ini: unknown key name "Left Windows" for <control>` and the bind
  was gone.
- `Menu` was scancode 118, a key no PC keyboard sends: the bind was kept
  in name and never fired, with nothing in the log.

The baseline (`adfbbf8`) has the same read and the same order, so this is
upstream's behaviour, found here; no fork change caused it. A Mac's Option
and Command binds were lost the same way until MAC-003 (FORK-093, Task 10).

**Now:** on Windows the bind reader asks
`portWindowsKeyName` before it asks SDL. It gives scancode 101 for `Menu`
and `Application`, 227 for `Left Windows` and `Left GUI`, and 231 for
`Right Windows` and `Right GUI`, in any case, and 0 for every other name,
which is then read by SDL as before. The six names therefore read the same
before and after SDL's video starts: an existing `kbm.gedevice` with
`Menu` or `Left Windows` in it works again without being rewritten, and
the console's `set`, which reads once video is up, takes `Left GUI` and
`Right GUI` (the names the Windows launcher's key map writes for the
Windows keys, `tools/GELauncher.cs`) and `Application`, which SDL no
longer knows by then.

- Names are still written as SDL gives them; only the reading changed. The
  bind screen shows the same names as before.
- `Menu` can no longer name scancode 118 on Windows. Nothing is lost: once
  its video has started SDL itself reads `Menu` as 101 there, and no PC
  keyboard sends 118.
- No setting, and nothing in `midas.ini`: the binds are in the keyboard's
  record.
- Not changed: Linux, which still logs a Windows file's `Left Windows`
  as unknown, and a Mac, which still reads a Windows
  file's `Menu` as SDL's separate Menu key (it asks its own table only for
  names SDL does not know). Those are binds carried from one platform to
  another, the open item MAC-003's plan leaves with the owner.
- The Xbox build has no keyboard and does not compile the hook.

For a later merge: the hook is one `#if defined(_WIN32) &&
!defined(GE_XBOX)` block in `videoParseBindValue`, just before upstream's
`SDL_GetScancodeFromName` call and beside FORK-093's macOS block after it,
with one include at the top of the file.

**Sources:** [`port/src/port_key_names.c`](../port/src/port_key_names.c)
and [`port/include/port_key_names.h`](../port/include/port_key_names.h)
(the table; no SDL, so the harness builds the file alone);
`videoParseBindValue` in [`port/src/video.c`](../port/src/video.c) (the
hook, with compile-time checks that SDL's scancodes are the table's
numbers); [`scripts/port/test_key_names.sh`](../scripts/port/test_key_names.sh)
and [`.c`](../scripts/port/test_key_names.c), named in
`.github/workflows/windows-release.yml`'s harness list.

**Validation:**

- `bash scripts/port/test_key_names.sh` in the x86_64 container: `PASS` at
  32 and 64 bits (the six names, any case, and seven names it must leave
  to SDL, among them `NULL`). `test_start_input.sh`, which builds
  `video.c`'s reader, passes there at 64 bits (its 32-bit half is skipped
  in that container, which has no i386 SDL2 headers; neither half
  compiles the Windows hook), and `test_harness_widths.sh` passes.
- The game, the 32-bit Windows build from the worktree's own `build_win`,
  run hidden and silent for 200 frames from a folder of its own with
  `l=Menu`, `b=Application`, `dpad_up=Left Windows`, `dpad_down=Right
  Windows` and `dpad_left=Left GUI` written into `kbm.gedevice`: no
  `unknown key name` line. The build before the change logged the line for
  `Left Windows` and for `Right Windows` from a file with the same five
  names.
- The 64-bit gate at this change, x86_64 container: `392`, `435` and
  `433 files compiled, 0 failed` (gate, gate-video and gate-mingw, the
  last being the Windows x64 tree, which compiles the hook), `OK: 0
  narrowings in 0 files, all allowed`, `OK: 3 unprototyped calls in 3
  files, all allowed`, `OK: 121 pointer-only types`. On the host: `OK: 24
  truncating casts in 11 files, all allowed` and `OK: 1661 sites, all
  reviewed`.
- The hand gallery was regenerated, since `video.c` is one of its
  rendering inputs (not strict tier): 108 cases verified in each of two
  passes, `Changed image cells: 0`.
- **Not checked:** nobody pressed the Application or a Windows key on the
  bind screen and restarted. That Windows' SDL gives those keys scancodes
  101, 227 and 231 is SDL's own table; that `Menu` now comes back as 101
  in the game rests on the harness and on the hook's place before SDL's
  read, since the game's log and the bind file name 101 and 118 alike
  once video is up. Whether Windows lets a game hold the Windows key
  without opening the Start menu was not looked at either.
- No benchmark or late-load audit: the reader runs when the binds are
  loaded and when the console sets one, never in a frame.
