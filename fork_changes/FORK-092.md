# FORK-092 — Linux weapon icons, icon cache and save transfer dialogs

**Status:** Implemented on 2026-11-25 at the owner's request, during LP64-007
Task 10's hardware session, after the owner played the x86_64 Linux package in
WSLg on the laptop (RTX 3070 through Mesa's d3d12 driver; Ubuntu 24.04, Mesa
25.2.8, zenity 4.0.1, GTK 4.14.5). Five faults; each fix below (the fifth
found on CI's `f069653` package and fixed after it).

**1. Weapon icons drew nothing under Mesa.** The weapon strip showed its cards,
the active bar and the caption, but no picture, on the RTX 3070 (Mesa d3d12)
and under llvmpipe. Task 8 Step 5 saw the same blank cards offscreen (FORK-089)
and left it to this session. The Windows game draws them on the same GPU,
with default settings: a scripted Dam start (`GE_STAGE=dam GE_CHEATS=guns`,
screenshots) showed every icon on Windows and none in WSL. The cache was
sound: its 38 images decode as weapon renders. A debug build in the x86_64
container (offscreen llvmpipe) showed the vertices, UVs and the uploaded
512x160 texture correct and bound to unit 0, with no GL error. The fragment
shader was the fault: `texel = vec4(texVal0.rgb, mix(texel.a, texVal0.a,
vInput1.a))` reads `texel` before it is set.

The icon draw (`gfx_ge_vector_overlay`, shape 4, `port/fast3d/gfx_pc.cpp`,
FORK-011) asked for `alpha_comb(G_ACMUX_TEXEL0, 0, G_ACMUX_SHADE, 0)`. In the
N64 combiner, 0 in the B and D slots is COMBINED, the previous cycle's output,
not zero (`G_ACMUX_COMBINED` is 0, `G_ACMUX_0` is 7). In a one-cycle draw that
is undefined. NVIDIA's own driver happened to start it at zero, giving TEXEL0
times SHADE; Mesa does not. Both icon passes (the rim and the picture) now use
`alpha_comb(G_ACMUX_TEXEL0, G_ACMUX_0, G_ACMUX_SHADE, G_ACMUX_0)`, which is
TEXEL0 times SHADE in any driver. The new shader is
`texel = vec4(texVal0.rgb, texVal0.a * vInput1.a)`. The other overlay draws
use `(0, 0, 0, D)`, where COMBINED cancels; a scan of the run's 180 compiled
programs found no other read of `texel` before it is set.

The two programs' ids change: the rim pass now maps to
`0000000001081000 10000001`, already in `tools/shaders_base.txt`, and the
picture to `0000000001088000 10000001`, added there. The old
`00000000d1d81000` and `00000000d1d88000` lines are removed, so the strip's
shaders still compile while loading (`web_target_progress.md`'s 2026-11-07
note added the old two for the same reason).

**2. A first launch on NVIDIA's WSL driver kept weapon names.** The icon worker
(`port/fast3d/weapon_worker.cpp`) wrote a valid cache, then crashed at exit in
NVIDIA's driver (`ge: icons: worker exited 139`; the game itself does the
same at every quit, FORK-089's Task 10 record). The game read the exit status
as a failure and showed names until the next launch. `prepare`
(`port/fast3d/weapon_cache.cpp`) now accepts the cache when it validates after
the worker ran, whatever the exit status: the file is replaced atomically and
checked against its CRC and the ROM fingerprint, and the cache did not
validate before the worker started. It logs `ge: icons: the worker failed
after writing a valid cache; using it`. Checked in the x86_64 container with a
fresh cache folder and an `LD_PRELOAD` library raising SIGSEGV from a
destructor at exit: the run logged `worker exited 139`, then that line and
`background preparation ready`. On the laptop the owner's first launch showed
icons from the next mission.

**3. The save transfer dialogs on Linux.** Export and Import (Files screen,
`port/fast3d/save_transfer.cpp`) failed in WSLg in several ways, each found in
the owner's runs:
- **No click reached the picker.** zenity's dialog took typing but no click.
  zenity alone took clicks, so the game was the cause. While the picker was
  open the game thread blocked in `read()`, so requests SDL had queued in
  Xlib's buffer were never sent, and XWayland kept the pointer lock it makes
  from a warped hidden cursor (FORK-091). The game now shows the cursor and
  leaves relative mode before a dialog, then waits with `poll()` and pumps
  SDL's events every 50 ms. That sends the requests and keeps the window
  answering; the events it queues reach the game after the dialog closes.
  Taking the game out of fullscreen while the dialog was open was tried and
  proved unnecessary: with pumping, a fullscreen game worked too, so that
  change was removed.
- **A chosen file was lost.** GTK 4 zenity inherited the game's
  `GALLIUM_DRIVER=d3d12` and segfaulted at exit in NVIDIA's driver (a
  self-closing `zenity --info --timeout=2` exits 139 with those variables), so
  the game read the exit as Cancel. Dialogs now run with GTK's GL off
  (`GDK_DEBUG=gl-disable` for GTK 4.14, `GDK_DISABLE=gl` for 4.16 and later):
  the same test then exits cleanly (5, its timeout), and `GSK_RENDERER=cairo`
  alone does not help. The picker also keeps a path it printed with its
  newline even if it then fails; both tools print that only on a confirmed
  choice.
- **No message, and Import could not be confirmed.** SDL could not open its
  message box under WSLg (`No message system available`), so the result
  message never showed and Import's confirmation always read as Cancel. When
  SDL's box fails, both use zenity (`--info`, `--error`, `--question`) or
  kdialog. Only a clean exit 0 confirms an import; a failed or crashed dialog
  is Cancel.
- **Where the files go.** An exported name without an extension gets `.json`,
  as the Windows picker's default extension does; Import lists only `*.json`,
  so the owner's backup saved as `aab` could not be found. Both pickers start
  in the folder of the last export, remembered in `.save-transfer-folder`
  beside the data (not a setting, so not on the Iron Sights page or in
  `midas.ini`; outside `save_backup.cpp`'s backup allowlist), else in the home
  folder. Import passes a file in that folder, since zenity 4 opened a
  folder's parent with the folder selected. The Windows dialog remembers its
  own folder and is unchanged.
- The game window is passed as the dialog's parent (zenity `--attach`,
  kdialog `--attach`) when SDL's X11 driver gives its id. zenity 4 ignores it
  ("DEPRECATED; does nothing") and still prints a warning; zenity 3 and kdialog
  honour it.
- Known limit: zenity 4.0.1 opens the suggested folder but leaves Export's
  name field empty, so the player types a name.

The runner is `port/fast3d/posix_dialog.{h,cpp}`: it finds zenity, else
kdialog, on `PATH`, builds the argument and environment lists before `fork`,
`execve`s without a shell, and reports the output and exit status. CMake adds
it to `ge_save_transfer` on non-Windows builds only. Mouse, keyboard and pad
reach the dialogs as the desktop gives them; browser touch has its own picker
(`portWebFileMenuRequest`), unchanged.

**4. Mouse-look under WSLg: not fixable here.** Turning stops at the screen
edge and runs backwards. That is WSLg's relative motion (FORK-091's last
paragraph, corrected today); no change was made.

**5. The menus lost the mouse after a mission.** On CI's `f069653` package the
owner paused, quit a mission and found the menu cursor would not follow the
mouse (keyboard only); the log read `mouse 0/s` from the release on. Leaving
relative mode, SDL warps the hidden cursor back, and XWayland turns a warp
under a hidden cursor into the pointer lock FORK-091 resets on focus; under
WSLg it then gets no motion. The day's first probe showed it too: no motion
for nine seconds after relative mode was switched off. `portMouseApplyCapture`
(`port/src/input_pc.c`) now calls `portXwaylandPointerReleased` after
releasing the mouse, which applies FORK-091's reset (show, then hide, the
cursor; X11 under a Wayland display, cursor hidden) and logs
`ge: input: XWayland pointer reset on release`. Linux native builds only.
`test_xwayland_pointer.sh` runs its seven cases through both resets
(`14 cases passed` at 32 and 64 bits). A local release package with it, on
the laptop: after a pause and quit the menu cursor followed the mouse.
`compare_win32.py commits HEAD WORKTREE` (this change against `f069653`):
`identical in loaded code and data; .buildid differs`.

**macOS (2026-12-05).** The macOS build (FORK-093, MAC-003 Task 7)
chooses the file in the system's own save and open panels, not through
zenity or kdialog, which a Mac does not have. `chooseFile` calls
`chooseFileMac` inside `#ifdef __APPLE__`, which runs
`portMacChooseFile` (`port/src/port_macos_panel.c`); the zenity and
kdialog code is the `#else` and is unedited. The panels list `.json`
files and start where the Linux pickers do, in the last export's folder
(`.save-transfer-folder`), else the home. The Export panel suggests the
same `iron-sights-saves-<time>.json`, adds `.json` to a bare name and
asks before replacing a file itself. The result message and Import's
confirmation are SDL's boxes.
[FORK-093](FORK-093.md) has the panel's account, its tests and the
visible check. Nothing in this entry's Linux or Windows behaviour
changes.

**Sources:** `port/src/port_xwayland_pointer.c` and its header
(`portXwaylandPointerReleased`), `port/src/input_pc.c` (`portMouseApplyCapture`),
`scripts/port/test_xwayland_pointer.c`, `port/fast3d/gfx_pc.cpp` (the icon combiner),
`tools/shaders_base.txt`, `port/fast3d/weapon_cache.cpp` (`prepare`),
`port/fast3d/save_transfer.cpp`, `port/fast3d/posix_dialog.h`,
`port/fast3d/posix_dialog.cpp`, `port/src/port_macos_panel.c`, `CMakeLists.txt`
(`ge_save_transfer`), `scripts/port/save_transfer.md`.

**Checks:**
- [ROM-free test](../scripts/port/test_posix_dialog.cpp) and its
  [runner](../scripts/port/test_posix_dialog.sh), in the workflow's tests step,
  against fake zenity and kdialog scripts: a chosen file with an argument
  holding a space and a quote, a tool that prints and then dies of SIGSEGV,
  Cancel, the kdialog fallback, no tool, and the GL switches (an existing
  `GDK_DEBUG` keeps its flags). `PASS (32-bit): 7 cases`, `PASS (64-bit): 7
  cases` in the x86_64 container; `test_harness_widths.sh` passes.
- CI's 64-bit gate lines on task-owned trees in the x86_64 container
  (`lp64_diagnostics.py gate`, `narrowing --check`, `unprototyped --check`,
  `lp64_pointer_types.py check`, `lp64_lto.py check`, `lp64_overlays.py check
  --no-defects`, `lp64_casts.py check`): all passed.
- Offscreen llvmpipe in the x86_64 container, Dam: the strip draws every
  card's weapon, pairs included, where it drew none before.
- Laptop, a local x86_64 release package of `9d4e0cb` plus this change: the
  owner saw the strip's icons, the first-launch icons, Export writing the
  file, the result message, Import opening in the export's folder and its
  confirmation.
- Smoke benchmark, Windows, RTX 3070 (`bench.py run --smoke`, `before` built
  from `HEAD` by `stock.py`, three repeats). Average fps before and after:
  default cradle-fight 567 and 566, dam-walk 907 and 897, temple-4p 658 and
  664; matched 717 and 718, 1182 and 1175, 809 and 836. Run-to-run ranges
  1-7%; every difference is inside them except matched temple-4p's median
  frame, 2% faster. One profiled matched dam-walk run of each:
  `bench_profile.py`'s largest differences are all under 0.1 ms a frame, the
  renderer's `gfx_run_dl` 0.697 and 0.663 ms. The browser runner was not run
  (two more browser builds); the picture pass's shader drops one `mix`.
- `late_load_audit.py --stage dam --keep` with both builds, then `--compare`:
  the only difference is the old build compiling the two old icon programs
  during play (the audit installs this checkout's shader list); the new build
  compiles no shader during play.
- `hand_gallery.py generate`: 0 image cells changed; `verify` passes.
- The 32-bit Windows program changes, as LP64-007 decision 13 allows when
  every changed function is named. `compare_win32.py commits HEAD WORKTREE`
  reports `different` (sections moved). Only three objects differ
  (`gfx_pc.cpp`, `weapon_cache.cpp`, `save_transfer.cpp`). Disassembled in the
  `goldeneye` container and compared function by function, with addresses and
  relocated immediates masked, the changed functions are
  `gfx_ge_vector_overlay` (the icon combiner), `prepare`'s locked callback in
  `weapon_cache.cpp`, and `portSaveTransferRequest` (with `message` and
  `confirmImport` inlined into it). The rest only moved. The edit keeps
  `gfx_pc.cpp`'s line count and changes only four lines, so its `assert`
  line numbers stay; a first draft that shifted them changed five more
  functions' constants and was corrected before this comparison. The smoke
  benchmark and the late-load audit ran on that first draft, which differs
  from this code only in those `assert` line numbers.
