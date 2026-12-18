# FORK-132 — Windows: the render thread is joined before exit() starts

**Status:** Proposed by a session on 2026-12-18, not asked for by the owner.
A harness for another change, which starts the 32-bit Windows game hidden
with a frame limit, found that the unmodified game often hung or crashed
while exiting. Fixed on the branch `claude/nice-antonelli-4f9491`; not
pushed. The number 131 is left for the ROM setup window, which holds it on
its own branch.

**Inherited behaviour:** With the render thread on (the default at any tick
but 60), upstream joins it from an `atexit` handler
(`portRenderThreadStop` in `port/src/video.c`), registered when the thread
starts. Every way out of the game is a call of `exit()`: the frame limit
(`GE_FRAMES`, `portPumpEvents` in `port/src/pcsched.c`), the window's close
box and `SDL_QUIT` (`port/fast3d/gfx_sdl2.cpp`), Exit Game
(`src/game/front.c`) and the quit keys (`port/src/input_pc.c`). The stall
watchdog (`portStallWatchdog` in `port/src/main.c`) ends a frozen game with
`_exit(3)`.

**The fault.** On Windows that join is inside `exit()`, and there it is too
late in two ways. Both need the main thread to call `exit()` while the
render thread is in a frame that uses a C++ function-local static for the
first time, which is what the first frames after the window opens and the
first frames of a stage are full of (in the runs below, the HD texture
pack's index in `hd_textures::beginFrame`).

- *The crash.* `exit()` runs its handlers newest first, and a static's
  destructor is registered when the static is first used. So the destructor
  of every static first used after the render thread started ran before the
  join, while the frame in flight still read the object: an access violation
  on `ge-render` (`ge: AV(first-chance) READ ... on thread N (not main,
  ge-render)`, under `hd_textures::Pack::index` from `gfx_start_frame`), and
  the process ended with 0xC0000005.
- *The hang.* The Windows C runtime holds its exit lock for as long as the
  handlers run, and `atexit` takes the same lock. A frame that first used
  such a static during the join called `atexit` and waited for the lock;
  the main thread held it and waited for the frame. The thread stacks of a
  hung game show exactly that: the main thread in `SDL_WaitThread` under
  msvcrt's `exit`, from `portPumpEvents`; `ge-render` in msvcrt's lock under
  `atexit`, from `hd_textures::beginFrame`, from `gfx_start_frame`.
- *The watchdog could not end it.* msvcrt's `_exit` waits for the same lock,
  so the watchdog printed `ge: STALL: frame counter frozen - exiting after
  dump` and joined the wait (its thread is the third in that lock in the
  dump). The game stayed until it was killed.

A player could meet both: closing the window in the first moments after it
opens did the same (the counts are below). `render_thread=0`, which several
audits and the hand gallery set for their own reasons, avoids it, since
there is then no thread to join.

**Now:** on Windows the render thread is joined before the C runtime's
`exit` starts. The game is linked with `-Wl,--wrap=exit` (`CMakeLists.txt`,
both widths, not the console), so every `exit()` in it calls `__wrap_exit`
(`port/src/main.c`), which calls `portRenderThreadStopBeforeExit`
(`port/src/video.c`) and then the real `exit`. Out there the frame in flight
finishes with every static alive and the lock free, and the thread ends; the
handler in the `atexit` list then finds no thread. An `exit()` from the
render thread itself (a fatal error there) is not joined, as before, and
only the first caller joins. `PORT_WRAP_EXIT` is defined for those two files
with the flag, since `__real_exit` has a meaning only under it.

The watchdog now ends the game with `TerminateProcess`, which takes no lock
of the C runtime's, so a main thread wedged inside `exit()` for any other
reason is still ended with code 3. As with `_exit`, no exit handler runs.
`GE_STALLTEST=exit` (beside `GE_STALLTEST=1`, `main` in `port/src/main.c`)
makes that case on demand: it registers an exit handler that never returns,
so the main thread parks inside `exit()` with the lock held.

Nothing a frame draws changes, and no setting is added.

*Not changed.* Other systems keep the join in the `atexit` list: their C
libraries let go of the list's lock while a handler runs, so the hang does
not arise there, and Apple's linker has no `--wrap`. The order that makes
the crash is the same on every system; it was not looked for there. The
harnesses that set `render_thread=0` are left as they are.

**Sources:** `port/src/main.c` (`__wrap_exit`, the watchdog's exit),
`port/src/video.c` (`portRenderThreadStopBeforeExit`), `CMakeLists.txt`
(the flag and `PORT_WRAP_EXIT`, in the `WIN32` block beside
`--subsystem,windows`). A later upstream change to how the game exits, or
to the render thread's stop, meets this hook in those three places.

**Validation:** All on 2026-12-18, the 32-bit Windows game built in this
worktree's own `build_win`, each start hidden and silent in its own folder:
`midas.ini` with `fullscreen=window`, `vsync=0`, `maxfps=0` and the render
thread at its default (on); `SDL_AUDIODRIVER=dummy`, `GE_NOINPUT=1`,
`GE_NOINISAVE=1`, `GE_SEED=1`, `GE_FIXEDTICK=1`, `GE_NOSLEEP=1`,
`GE_WINDOW=640x480`, `GE_WINDOW_HIDDEN=1`, `GE_NOMSGBOX=1`, no `GE_STAGE`
(the front end) unless said. A start counts as hung when it has not left
after 15 s (before) or 40 s (after).

| Starts | Before (commit `f70dbf8b`) | After |
| --- | --- | --- |
| `GE_FRAMES=1500`, 30 | 21 left with 0, 6 hung, 3 ended 0xC0000005 | 30 left with 0 |
| `GE_FRAMES=90`, 30 | 29 left with 0, 1 hung | 30 left with 0 |
| `GE_FRAMES=1500`, 100 more | | 100 left with 0 |
| `GE_FRAMES=90`, 70 more | | 70 left with 0 |
| `GE_FRAMES=1500` in Dam (`GE_STAGE=dam GE_STAGE_AFTER=1 GE_SKIPINTRO=1`), 30 | | 30 left with 0 |
| Window closed 0 to 50 ms after the render thread starts, 30 | 26 left with 0, 2 hung, 2 ended 0xC0000005 | 30 left with 0 |
| Window closed 0 to 600 ms after it starts, 30 | 30 left with 0 | 30 left with 0 |

- The session that found the fault counted, with the main checkout's exe of
  the same commit: 6 of 8 hung at 1,500 frames; 1 hung and 1 crashed of 14
  at 90; in Dam 3 of 10 hung; with `render_thread=0`, 12 of 12 left with 0.
  The rate follows how busy the machine is.
- The window was closed as the close box closes it, by posting `WM_CLOSE`
  to the game's hidden window (so the path is `SDL_WINDOWEVENT_CLOSE` and
  `exit(0)` in `gfx_sdl2.cpp`), with `GE_FRAMES` at 100,000,000 so that no
  frame limit ended the run. The "before" starts of those two rows ran the
  main checkout's exe of 2026-12-12, which has no fix. A close posted before
  the game pumps its first events is dropped and the game runs on (seen
  once, 0.23 s after the start), so the delay is counted from the log's
  `render thread ON` line.
- Exit Game and the quit keys were not driven by a script. They are the same
  call: in the linked exe's disassembly the import thunk of `exit` is called
  from one place, `__wrap_exit`; the import's slot is read by that thunk
  alone; and 54 places call `__wrap_exit`.
- The stacks were read from a hung game by a script that suspends each
  thread, walks its frames and names them from `ProjectMidas.map` and the
  DLLs' export tables; no debugger was used.
- The table's "after" starts ran the first build with the fix. The exe of
  the sources as committed (the test hook and two comments later) was run
  again: 30 of 30 left with 0 at 1,500 frames, at 90 frames, and with the
  window closed 0 to 50 ms after the render thread starts.
- *The watchdog.* With `GE_STALLTEST=exit` and `GE_FRAMES=90`, 5 of 5
  starts logged `frame limit reached`, then the watchdog's three samples
  (the main thread asleep in the handler under msvcrt's `exit`) and ended
  with code 3 after 7 to 8 s. `GE_STALLTEST=1` ended with code 3 after 63 s,
  as before. The old `_exit(3)` has no such run, since the hook is new; its
  wait is in the hung game's stacks above.
- *Windows x64.* A MinGW x64 tree built in this worktree for the check and
  removed after it (`build_win64`, Debug, `GE_VIDEO=ON`,
  `GE_ROMDATA_FALLBACK=OFF`, no Sentry) links with the flag
  (`__wrap_exit` and `portRenderThreadStopBeforeExit` are in its map), and
  its exe left with 0 in 30 of 30 starts at 1,500 frames, 30 of 30 at 90 and
  30 of 30 with the window closed 0 to 50 ms after the render thread starts;
  `GE_STALLTEST=exit` ended 2 of 2 with code 3. The x64 game was not run
  without the fix.
- In the x86_64 container (GCC 13), over the sources as committed:
  `lp64_diagnostics.py gate` over `build/lp64/gate`, `gate-video` and
  `gate-mingw` (401, 446 and 444 files compiled, none failed),
  `narrowing --check` and
  `unprototyped --check` pass, and `lp64_pointer_types.py check` passes
  (121 types). On the host, `lp64_casts.py check` (24 casts, all allowed)
  and `lp64_overlays.py check --no-defects` (1,662 sites, all reviewed)
  pass.
- The hand gallery was regenerated with this worktree's exe, since
  `video.c`, `main.c` and `CMakeLists.txt` are among its deferred inputs:
  no image cell changed. No render benchmark was run: nothing drawn or
  computed in a frame changed.
