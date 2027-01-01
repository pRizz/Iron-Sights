# FORK-019 — Native first-launch weapon image cache

**Status:** Implemented on Windows, Linux (since 2026-11-07) and macOS
(since 2026-12-05, MAC-003 Task 6, FORK-093); other targets read no
cache and use names.

Replaced rebuild-time embedding (FORK-011) with local preparation by an isolated
copy of the current game's renderer. First launch with a validated ROM renders
all 35 weapon/wardrobe images at 2048x1536, checks exact repeated black/white
pixels, recovers transparency and downsamples with premultiplied area sampling
to 512x160 RGBA. Players need no Python, compiler, admin rights or downloads.
(Since 2026-11-07 preparation runs in the background; see below. Before,
a progress window allowed Esc/close to skip and continue with names.) Scoped
intentional-wait tracking prevents the Windows hang watchdog from killing a
healthy preparation that exceeds its normal startup grace. The helper
uses neutral settings and no player campaign files, references the ROM without
copying it, and removes temporary program files after exit.

A per-user SDL application-data cache is keyed by ROM fingerprint and generator
version. Version 2 adopted the watch model forearms (FORK-017), replacing cached
sleeve projections; version 3 expanded their forearm bodies. Version 4 replaces
the narrow wrist joints using measured native/source wrist bounds, a coordinated
palm/arm taper and a refitted watch. Version 5 adds the shared renderer's
skin-only brightness correction to blend exposed wrists/forearms with hands.
Version 6 measures the shared wrist seam and directly stitches the forearm edge
to the native chopping hand's polygon outline. It also closes the inherited
open clothing rim, preventing gaps seen inside the cuff (FORK-017).
Version 7 adds the tank image in slot 38 (39 slots, 36 rendered images), for
the weapon strip's tank card (FORK-009). The tank has no first-person gun model,
so the export harness loads the world prop, hides the parked tank's muzzle-flash
parts and draws its highest-detail LOD. The usual 35-degree camera frames it by
bounding radius as a side profile, cannon to the left. An isolated full
preparation rendered 36/36 images with exact repeats and wrote a correctly sized
cache. Sources: `port/src/port_weapon_export.c`,
`port/include/port_icon_cache_format.h` and `port/fast3d/weapon_cache.cpp`;
`scripts/port/test_icon_cache.c` covers the 39-slot layout.
Version 8 adds the watch laser in slot 23 (37 rendered images; only the
detonator slot 30 stays empty). The inherited watch-item renderer already draws
it as Bond's watch. An isolated full preparation rendered 37/37 images with
exact repeats and wrote a correctly sized cache.
Version 9 adds the rifle butt in slot 39 (40 slots, 38 rendered images) for the
weapon strip's unarmed card while Bond owns the sniper rifle (FORK-009). The
export harness draws the sniper rifle's watch-menu model turned stock-first and
tilted 20 degrees muzzle-down so the butt is raised, rotating its framed point
with the model. A first pose dipped the stock instead; play-testing preferred
the raised butt.
`test_icon_cache.c` checks the new slot. An isolated preparation rendered all 38
images with exact repeats and wrote a cache that the HUD audit then used.
The validator, runtime loader (`weapon_cache.cpp`) and tests now share one
slot rule, `portIconSlotStored`, in `port_icon_cache_format.h`. A play-test found
that the loader still treated slot 23 as empty: it rejected the new cache, so icon
mode fell back to weapon names. With the shared rule, an isolated icon-mode HUD
audit reuses the existing version-8 cache and shows weapon images.
Older versions are not reused. The version-6 cache rendered all 35 images
with exact repeated black/white pixels; its six corrected wrist/forearm
variants were visually reviewed. Headers, dimensions, complete slot coverage,
sizes and CRC are checked.
Generation is serialized per cache folder and published atomically. Invalid
caches regenerate; storage errors, generation failure or skipping preserve text
fallback. Wide Windows process/filesystem APIs and UTF-8 SDL paths support
Unicode. Scoped locks/process/window cleanup handles exceptions. About reports
readiness; last-preparation.log retains diagnostics. The HUD reads cached images,
including all six wardrobe icons and the selected-weapon caption. Generated
cache data stays out of Git. FORK-022 commits final rendered review PNGs under
its narrow exception. The optional Python PNG exporter remains for inspection.
The later first-person palm/grip fixes (FORK-004/FORK-017) retain cache version 6:
regenerating all 35 images after those fixes matched the preceding cache
byte-for-byte on the audited laptop, including the six unarmed wardrobe icons.
The exporter now explicitly enables geometry depth testing before drawing its
fixed model view, rather than inheriting the preceding gameplay gun's depth
state. This prevents the pistol depth-layer restoration from changing icon
occlusion. A fresh 35-image preparation after the wrist skin-mapping fix matched
the preceding version-6 cache byte-for-byte; no cache version change is needed.

**In-process icon stage for the web player (2026-11-07).** The browser
cannot start a worker process, so a web launch without a cache prepares the
icons inside the game, behind the startup screen. `portIconCacheInit` arms the
stage (the cache now lives in the persistent `/user/Data/Cache`); the front
end's direct launcher (`portDirectLaunchTick`) plays Dam in place of the boot
sequence; export mode (`portWeaponExportEnabled`) is on for that stage only, so
the worker's hooks (8-frame schedule, intro, swirl and world skips) apply
unchanged and no cheats are needed (a worker without `GE_CHEATS` wrote a
byte-identical cache). `gfx_pc.cpp` treats the window as 2048x1536 (4:3) and
renders single-sampled into the game framebuffer for the stage, so a canvas of
any shape, widescreen, low resolution or MSAA settings change nothing: earlier
attempts leaked the window's aspect into the tank (a world prop drawn through
the game's widened projection) and clipped it. Each tagged frame is read back
as RGBA (`gfx_opengl_read_framebuffer_rgb`; WebGL guarantees no RGB read)
before presenting. Failures end the stage instead of exiting. When the last
image is recovered the cache is written and, from the game thread
(`portIconStageTick`; captures may arrive on a render thread), the stage fades
out the attract demos' way (`ramromFadeToTitle`); `MENU_RUN_STAGE` then routes
to the legal screen as for a demo (`portIconStageIsCurrent`, asked as the
stage starts) and the boot sequence runs normally. The first front-end tick
after the stage ends it, also when it ended early (counted as failed); it gives
up after 60 s. Audio output is muted during it. The web wrapper shows a new
startup step, **Preparing weapon icons** (0-38), between graphics and the
start, waits in `engine.start()` while `_portWebIconStageBusy()` (at most
90 s), and persists the cache with the saves but keeps it out of backups
(`icon-cache-paths.ts`). Natively `GE_ICON_STAGE=1` runs the same stage for
testing. Checks: natively the stage took 4.6-4.7 s at default settings; its
caches were byte-identical across 1280x720, 1280x960 and 2048x1536 windows and
the player's defaults (widescreen, MSAA, threaded rendering) and within 0.1/255
of the worker's (sub-pixel edge differences on the rocket launcher, not
visible); the campaign EEPROM it leaves is byte-identical to a launch without
the stage; screenshots show the legal screen, logos, gun barrel and title
after it. `web/tools/icon-stage-audit.mjs` (private, actual ROM, Chrome): the
first launch showed Preparing graphics > Preparing weapon icons > Starting
GoldenEye, the stage took 12.8-15.7 s, a 12,779,712-byte cache reached
`/user/Data/Cache`, a reload reused it without the step (2.7-5.0 s to start)
and the first Dam mission latched the icons (the strip shows them). Web unit
tests (222), TypeScript, site verification, the startup, launcher, room,
storage, filesystem, touch and sampler audits, the touch and logo bridges and
the menu-pointer test pass; the startup audits now count seven steps. Not
checked: Safari and Firefox, phones, and the browser's 12.7 MB of IndexedDB on
a low-quota device.
The native worker process code (its settings, child process, lock and
leftover-folder cleanup) moved out of `weapon_cache.cpp` into
`port/fast3d/weapon_worker.cpp` (`weapon_worker::withLock`, `removeStale`,
`generate`), keeping the cache file under the file-length limit; after the
move the forced worker and background preparation still wrote caches
byte-identical to the baseline, the in-process stage its own, and none left a
worker folder. The private browser audit is `bun run audit:icon-stage <rom>
<out> <origin>` (`web/tools/icon-stage-audit.mjs`).

**Strip shaders compiled ahead (2026-11-07).** The strip's two icon shaders
(`00000000d1d81000 10000001`, the alpha rim, and `00000000d1d88000 10000001`,
the image) were missing from the shipped prewarm list `tools/shaders_base.txt`
(87 to 89 lines), because missions with text names never use them. So the first
mission with icons compiled them in the frame the strip first drew, a pause
of a few hundred ms on mobile web just as the strip appeared. Natively a run
with icons recorded exactly these two programs beyond the list, and a run with
names recorded none. Browser check: `bun run audit:strip-hitch <rom> <out>
<origin> [cpu-throttle]` (`web/tools/strip-hitch-audit.mjs`; private, actual
ROM, fresh Chrome profile, 4x CPU throttle; optional CPU profile and trace with
`MIDAS_PROFILE=1` / `MIDAS_TRACE=1`) served one build with only that file
swapped. The frame where the player gets control took 120 and 330 ms with the
old list and 27 ms in both runs with the new one. No phone was tested. There
are no setting or input changes.

**Background preparation (2026-11-07).** A launch without a cache no longer
waits: `portIconCacheInit` starts an SDL thread that takes the cache lock,
removes `worker-*` folders a launch that quit mid-preparation left behind,
runs the worker and reads the result, while the game boots. The finished
cache is published with an atomic flag, and the HUD latches it at a mission
start (`portIconCacheLatch`, called from `portHudReset`, which runs for every
player at stage start and on respawn): `portIconAvailable` and
`portIconCacheReady` answer from the latch, so a mission started before the
icons were ready shows names throughout, and icons never appear mid-mission.
The `icons` array is written only before the flag is set and is never
destroyed, since a quitting game may run static destructors while the thread
still writes it. The worker runs below normal priority and dies with the
game: on Windows a kill-on-close job object (created running, then assigned:
a suspended child orphaned by a game quitting in between stayed suspended
forever in testing), on Linux `PR_SET_PDEATHSIG` from the waiting thread
plus `nice(10)`. The progress window and its Esc skip are gone; About reads
`Preparing in the background (weapon names until ready)`, then `Ready`
(with "shown from the next mission" until a mission latches it).
`GE_ICON_CACHE_FORCE=1` keeps foreground preparation for harnesses such as
the review gallery; `GE_ICON_CACHE_BACKGROUND=1` lets a scripted run prepare
in the background. Weapon Strip Style now defaults to **Icons**
(`weapon_hud_icons=1`, FORK-009); existing settings files keep their value.
Checks: `test_hud.sh` (the new default, `portHudReset` latching) and
`test_ads.sh` (the option row's default) pass. Windows, fresh cache folders,
no `weapon_hud_icons` line: a Dam mission launched after about 15 s showed
icons; one launched at once kept names for the whole mission although the
cache finished early in it; a game quitting about 4 s in left no worker
process, and the next launch removed its `worker-*` folder and prepared the
cache. Slow-frame logs of a 900-frame start were alike with and without
background preparation (one frame over 30 ms each; the worst, 55 ms, in a
control run). The review gallery's forced preparation still works. Linux
(Docker, Xvfb, software GL): background preparation finished in 18 s, a
quick quit left no worker, and the next launch cleared its folder.

**Faster preparation (2026-11-07).** A first launch's icon preparation took
about 27 s of worker time (about 31 s with the game's own start). Measured
on the audited laptop, it was 38 images x 32 frames at the worker's 60 fps
cap, plus the Dam intro and Bond swirl that three Start presses cut short;
each frame also drew the whole level, which the capture then cleared. Now:
- each image takes 8 frames (`PORT_ICON_FRAMES`, `port_weapon_export.c`): 4
  frames to settle (3 sufficed, 2 failed the repeat check on the first
  image) and the black, white, black, white captures on consecutive frames;
- in export mode the game ends the overview camera and the swirl itself
  (two hooks in `bondview2.c`; the swirl still waits for the AI pass that
  Silo and Statue need) and skips `bgLevelRender` (`lv.c`), so the replay is
  neutral input;
- the worker runs at `maxfps=240`, as fast as the GPU draws (240, 500 and
  1000 measured the same; uncapped stalled on Xvfb's 0 Hz display), with a
  3,000-frame safety limit;
- each image's alpha recovery (about 40 ms) runs on an SDL thread while the
  next model renders (SDL's C threads: `<thread>` pulls in `<semaphore>`,
  which this target's own `limits.h` breaks on Linux).
The worker now takes 5.4-6 s and a forced first launch about 9 s, and every
run's cache was byte-identical to the 27 s baseline's (12,779,712 bytes). The
optional `generate_weapon_icons.py` exporter also sends neutral input now
(a Start press once gameplay began would open the pause watch) and still
produced its 35 PNGs. Parallel workers were considered and not used: each
pays about 3 s of start-up, more than the remaining rendering. On Linux the
software-GL check above now finishes in 10 s, with a cache byte-identical to
the slow schedule's.

**Linux generation (2026-11-07).** Linux builds had read a cache but never
made one, so their weapon strip always showed names. `generate()` now has a
Linux branch: it runs the game's own binary (`/proc/self/exe`) as the worker,
forked and exec'd with a private environment (the player's `GE_` variables
dropped, the worker's added) and `GE_DATA_ROOT` set to a temporary folder, so
the worker's `midas.ini`, input replay and logs live in that folder and
nothing is copied: a copied binary could miss the libraries bundled beside it.
(main.c appends `/IronSights` to `GE_DATA_ROOT` and then drops the last part
as the executable's name, so the root is the folder itself; a first version
wrote the worker's files one level down, where it never read them.) Checks:
the Linux build compiles; in a Docker container with Xvfb and
Mesa's software renderer, the 32-bit Linux worker (its settings as
`generate()` writes them, a 1024x768 window and a raised frame limit, since
software GL draws a frame in about 5 s and the real 1,800-frame limit ends
first) rendered all 38 images with exact repeats and wrote a 12,779,712-byte
cache whose 39 slots decode to correct renders. A forced first launch there
reached the worker and lock as designed but timed out for the same reason.
On Windows a forced isolated generation still wrote a full cache in 31 s.
Not checked: a full first launch on Linux hardware GL. A per-user `flock` on `weapon-icons.lock`
replaces the Windows named mutex (released if its holder dies); 180 s send
SIGTERM, then SIGKILL. The worker settings,
replay and log copy are now shared by both branches
(`kWorkerIni`, `kWorkerReplay`, `kWorkerEnv`, `showProgress`, `keepLog`).

**macOS generation (2026-12-05).** The macOS build (FORK-093, MAC-003
Task 6) takes the Linux branch of `generate()`. The worker is the game's
own binary, named by `portMacExecutablePath` because there is no `/proc`,
and it runs with `GE_DATA_ROOT` set to a temporary folder, under the same
`flock` on `weapon-icons.lock`. Two parts differ from Linux:
- macOS has no `prctl`, so the worker's `main` calls
  `portMacDieWithParent` (a libdispatch process source on its parent) and
  ends with the game.
- Its environment sets `SDL_MAC_BACKGROUND_APP=1`, which makes `main`
  mark the process `LSUIElement` before SDL starts, so the worker has no
  Dock icon and never takes the keys from the game.

The default cache folder is `SDL_GetPrefPath`'s
`~/Library/Application Support/IronSights/IronSights/`. The platform
check's cases (h) to (j) test the foreground and background preparation
and the worker's end. On the owner's Mac the worker took about 3 s, and
the game's frames while it ran are in FORK-093.

**The worker is silent (2026-12-07).** The worker is a second game
playing Dam, with every weapon, behind the first game's startup screens.
Nothing kept it from the speakers: its environment is the player's less
the `GE_` variables, its `midas.ini` has no sound settings (so music and
sound at their default 70%), and the only mute is for the in-process
stage (`portIconStageActive`). The owner heard Dam's music and a gun
being cocked over the Legal screen on the Mac's first start, and not on
the next, when the cache was reused. Shown without a sound being played:
a game started with the worker's environment and SDL's dummy driver
logged `opened the default device on driver 'dummy'`, `global volumes -
music 70%, sound 70%` and `first nonzero sample`, and never `muted`; and
one started as the worker with `SDL_AUDIODRIVER=disk` wrote 428 KB of
sound to the file named. Now `portAudioInit` (`port/src/audio_pc.c`), in
a process with `GE_ICON_WORKER` set, sets `SDL_AUDIODRIVER=dummy` before
it opens a device, over whatever the environment names. The dummy driver
takes the sound at a device's pace and plays nothing, and it is what
every automated run of the worker has had (the tools' environment sets
it, which is why no check heard this), so the worker's timing and its
icons are as measured before. The code is the same on Windows and Linux,
where the worker's environment is built the same way; the fault was
heard only on the Mac, and on those two it is fixed by reading, not by
ear. The macOS platform check's case (n) starts the game as the worker
with SDL told to write its sound to a file, and fails if any driver but
`dummy` is opened or the file appears: it failed before the change
(`the worker opened the sound driver(s) ['disk']`) and passes after.
FORK-093 has the checks' figures. Not yet done: hearing a first start on
a Mac with an empty cache, which is the owner's to try. A separate
finding, left as it is: only a Windows game writes
`Data/Logs/ge_direct.log` (`portDirectLaunchLog` in `port/src/main.c`),
and the Linux and macOS worker's output goes to `/dev/null`, so
`keepLog` has nothing to copy there and keeps no `last-preparation.log`
(seen on the Mac: none beside the cache after a preparation). The next
paragraph changes that on `macos/strict`.

**The worker's log on Linux and macOS (2026-12-07, on `macos/strict`).**
`last-preparation.log`, the worker's own log beside the cache, was kept
on Windows only: `keepLog` copies `Data/Logs/ge_direct.log` from the
worker's folder, a file only a Windows game writes, while the Linux and
macOS worker's stdout and stderr were opened on `/dev/null`. Now, off
Windows, `generate()` opens them on `worker.log` in the worker's folder
(the path is built before `fork`; the child only calls `open` and
`dup2`, and falls back to `/dev/null` if the file cannot be made), and
`keepLog` copies that file. Windows compiles the text it had: `unifdef
-D_WIN32` of `weapon_worker.cpp` is the same before and after, and
`compare_win32.py commits main WORKTREE` says `identical in loaded code
and data; .buildid differs`. The log is the worker's whole output, about
300 lines and 22 KB on the Mac (386 lines and 36 KB on Linux), replaced
at each preparation; it can name the ROM's path, as the Windows one
does, and stays in the player's own cache folder. The macOS platform
check's case (h) now fails without the file or without the worker's
`GE_STAGE direct launch` line in it (it failed before the change: `no
last-preparation.log beside the cache`), with three unit tests of that
reading. On Linux, in the aarch64 container with SDL's offscreen video
driver, a 64-bit video build prepared its icons in the foreground and
kept a log with the launch line and `prepared 1/38` to `38/38`. There
the copy showed mode 0200 inside the container: a probe that makes and
copies a file the same way gave 644 and 644 on the container's own disk
and 644 and 200 on the folder shared from the Mac, so it is the shared
folder's doing; on the Mac the kept log is `rw-r--r--`. Nothing here
runs in a frame or loads anything in play. `weapon_worker.cpp` is strict
tier, so this was made on `macos/strict` and landed on `main` on
2026-12-07 by a laptop session, which regenerated the gallery with no
image cell changed (it draws nothing). FORK-093 has the checks' figures.

**The in-process stage off screen, behind a progress screen (2026-12-10,
on `tvos/icon-stage-overlay`).** On a fresh Apple TV install the
in-process stage (TV-003, FORK-123) showed every gun on black, white,
black and white for about 8 seconds: the stage rendered into the
off-screen game framebuffer, but the frame-end present copied each frame
to the TV. Windows, Linux and macOS never showed it (their worker's
window stays hidden) and the browser's startup screen covered it. The
owner asked for the frames to stay off screen and a short progress
indicator meanwhile, and chose a native tvOS overlay over a screen drawn
in the game's font ([the design](../scripts/port/apple_tv_icon_overlay.md),
[the plan](../scripts/port/apple_tv_icon_overlay_plan.md)).
What the progress screen shows comes from a plain C model,
`port_icon_progress.c`: the stage's start shows "Preparing weapon icons
0/38", each image made moves the count and the bar, and the stage's end
(made, failed or timed out) hides it; an update after the end is
ignored, and the view asks whether the stage still runs when it applies
a state (`portIconProgressShows`), so a step the render thread queued
before the end cannot show the screen again after it.
`test_icon_progress.sh` runs its eight cases at every width
`harness_widths.sh` offers (64-bit only on the Mac) and is named in
`windows-release.yml`.
The frames stay off screen (`gfx_pc.cpp`, `gfx_present_or_blank`): while
`portIconStageBusy()` (pending, playing, finishing or returning to the
title), the frame-end present, and the console's early one, bind the
window and clear it to black instead of copying the game framebuffer; the
capture still reads the game framebuffer. Outside the stage the present is
the same call as before. Frames that do not render through the game
framebuffer (while the stage is pending or fading back to the title, at
1x MSAA and the window's own size) still reach the window; on tvOS the
progress view covers them until the stage is over. On the Mac (`GE_ICON_STAGE=1`, a hidden window,
a scratch data root and cache folder) the build before and after each
made 38/38 and wrote a cache (4,039 and 3,804 ms), and the two caches are
byte-identical, so blanking the window changes nothing captured.
Input reads neutral while the stage is busy (`libultra_shim.c`): the
console's branch, which zeroes every pad and skips the controllers'
merge, now also runs for the stage, and the browser's touch poll is
skipped. The keyboard and the mouse wheel are blanked in `videoGetPad`
(`video.c`) as for the console, so their Port actions (graphics toggles,
suspend points, Tab, noclip) do not fire either; the browser's SDL hears
keys on the whole page, and a Bluetooth keyboard can drive the Apple TV. A press could otherwise open the watch
or spoil a capture under the progress screen; on tvOS the merge also
presses Start when the app leaves for the Home screen with play live,
which would open the watch mid-stage. Mouse look is not held: the
browser's startup screen keeps the pointer off the canvas and tvOS has no
mouse. With a synthetic walk (`GE_DRIVE=1`, `GE_SKIPINTRO=1`) the build
before this change still wrote a cache byte-identical to an undriven
run's, so stick input did not spoil a capture there (after the change
the walk is held too); a button or key press can be sent only by a
person (a replay applies after this point), so the Apple TV run covers
it. `test_inputrec_headless`,
`test_save_widths` and `test_lp64_compare`, which include
`libultra_shim.c`, pass.
On tvOS the model drives a native view (`port_tvos_progress.m`,
`portTvosIconProgressShow`): a black view over the game's window with the
label in the system font (38 pt, white) and a 600 pt bar under it, added
when the stage begins, updated as each image is made (from the render
thread through the main queue; the model's changes and the copy handed
over are taken under a spin lock), removed when the stage ends, made or
not; it takes no focus or presses. If no window is found as the stage
begins, a later step adds the view; a stage that fails before its first
image then shows only the black window. The browser keeps its own startup screen.
While the stage is busy the remote's Menu reaches the Home screen
(`front.c`'s tvOS call counts the stage as an intro screen): with input
held, the game had no use for it. FORK-123 has the tvOS runs.
Sound is muted for the whole stage (`audio_pc.c` asks
`portIconStageBusy`, where it asked `portIconStageActive`), its fade back
to the title through Dam included: on the Apple TV the owner heard Dam's
music near the end of the progress screen, because the mute ended when
the last image was made and the fade played unmuted. A Mac run
(`GE_ICON_STAGE=1`, hidden) logged `ge: audio: unmuted` before the new
`ge: icons: the stage is over, back at the title` line, and after the
change only after it.
The cost, `bench.py run --smoke --hidden` on the Mac (both builds hidden,
one session, three repeats; `GE_PROFILE` is Windows-only, so no profile):
Render ms before and after 1.92 and 1.91 (Cradle), 1.23 and 1.22 (Dam
walk), 1.89 and 1.87 (Temple 4p) at the default preset, and 0.71 and
0.71, 0.43 and 0.43, 0.63 and 0.63 at the matched one; average fps
moved between -0% and +4%, inside the runs' own 2-12% range. The load
audit (`late_load_audit.py`, every stage, hidden, before and after on
the final build) found the same late events on every stage (1,542 on Dam
both times), no shader compiled during play in either, and frames over
budget 1 before (Statue) and 2 after (Dam, Silo), each about 4 ms of
loading and within the runs' noise: the change adds no late load. The
view is made at the stage's start, before the title. A review of
the whole branch found the keyboard gap and the late-step race above;
both were fixed before the Apple TV run.

**The start step after the icons in the browser (2026-12-19).** The
browser's first start showed **Preparing weapon icons** and then took its
startup screen down without the last step. The game reports **Starting
GoldenEye** as the stage ends (`portIconStageFrontTick`), in the step that
also clears the stage, and `engine.start()` took the screen down on the
first animation frame that found `_portWebIconStageBusy()` clear. In a
measured run the label was in the page for 0.9 ms and no frame painted it;
a start without the stage shows it for about 144 ms, until the game's third
frame. It had been so since the stage's first commit.
`web/tools/icon-stage-audit.mjs` read the page's text every 50 ms and
asserted the step, so it passed only when a sample fell in that instant.
FORK-130's rendering audit met it on 2026-12-19: 2 failures in 4 runs on
the runtime of commit `67d0751a`, and 3 in 5 with a two-second wait added
before the labels were read.
The page now keeps the start step up after the stage until the title has
drawn three frames, as a start without the stage waits for the game's
first three. `web/src/startup-wait.ts` holds both waits as one step
function (`advanceStartWait`: boot, icons, title, done), which
`engine.start()` asks once an animation frame; the 90 s limit on a stage
that never ends is unchanged. Three frames are about 50 ms at 60 frames a
second, so the step is brief and gets no `WHATS_NEW.md` line. To show it
for longer the game would have to report it when the last image is made,
about 1.2 s before the stage's fade ends; that is a change to
`weapon_cache.cpp` and was not made.
The audit no longer samples. A `MutationObserver` reads every change of the
page's status line (`.startup-screen h1`, or `.launch-bar strong` with the
controls open) with the game's frame count, the wait for the start also
waits for the label to come down, and a new check fails when the start step
came down before the title had drawn three frames. `MIDAS_ANGLE` has no
effect on this audit, which starts the browser with its default backend.
Checks, in headless Chrome on the development laptop: against the page
from before the fix the new audit read the three labels in order and failed
on the new check ("0 game frames"); with the fix it passed ten runs in a
row, each with 3 game frames under the start step and 11.7-12.4 s of icon
stage. The startup UI audit, the actual-ROM startup audit (the room's
first start, which plays the stage) and the actual-ROM launcher audit
passed with the fix. The web unit tests
(312, five new for the wait) and TypeScript pass, and Prettier passes on
the four files changed (the audit did not before).

**Audits that close the controls during the stage (2026-12-19).** Several
private actual-ROM audits under `web/tools/` are older than the stage. They
open the page with `?controls`, press Play, wait for 240 drawn frames, close
the controls and press Resume game. Every audit run has a new browser
profile, so it plays the stage, and frame 240 arrives in the middle of it
(10.7 s after Play in a measured run whose stage ended at 16.5 s). Closing
the controls then pauses the page, which shows Startup paused with Resume
startup, and the startup screen covers Resume game, so the click timed out
after 30 s. The page works as designed and is unchanged. On the runtime
built from commit `12176e5b`, in headless Chrome on the development laptop,
`audio-quality-audit`, `audio-transition-audit`, `hitch-audit`,
`mouse-input-audit` and `start-input-audit` each stopped there.
`crosshair-size-audit` passed and needs no change: it waits for the game's
`GE_MENU harness:` line, which came 31 s after Play, after the stage.
`launcher-game-audit` passed three runs and is unchanged: its controls stay
open, so nothing pauses, and the 5 s it spends typing console commands
after frame 240 outlasted the stage, which ended 1.5 s into them in two
measured runs.
`web/tools/audit-startup.mjs` now holds the start those audits share.
`closeControlsAndResume` closes the controls, presses Resume startup when
the page offers it, waits for `.startup-screen` to come down, presses Resume
game if it is shown, waits for `_portWebIconStageBusy()` to clear and, when
the stage was playing at the call, for 240 more drawn frames, so that the
title has drawn as many frames before the audit's first key as it had
before the stage existed. The five audits call it in place of their own two
clicks; their checks are unchanged. `navigateToDam` and `captureGameplay`
in `native-game-audit.mjs`, which these audits share with the launcher,
icon stage, strip hitch and room game audits, took stage 33 or live
controls for Dam, and the stage reports both; they now also require the
stage to be over.
Checks, same browser and runtime: each of the five passed two runs in a
row (FORK-026, FORK-041, FORK-037 and FORK-024 have their figures), and
each still fails on a fault put into the page by a temporary copy of the
audit: mouse motion kept from the game under pointer lock ("Mouse did not
turn Bond"), Enter kept from it during play (the wait for the watch times
out) or always ("Normal menus did not reach Dam"), a pause that no longer
silences ("Paused output was not silent"), no AudioWorklet for the game
("Unexpected browser audio output"), and a 300 ms stall in Dam, which the
hitch audit's summary reported as one gap of 300 ms where the same run
without it reported none. The launcher audit (twice), this entry's icon
stage audit, the strip hitch audit and the room game audit pass with the
shared changes. The web unit tests (312) and TypeScript pass, and Prettier
passes on the seven files changed; `hitch-audit.mjs`,
`audio-quality-audit.mjs` and `mouse-input-audit.mjs` did not pass it
before and were formatted whole. `render-flash-audit.mjs` stopped at the
same place and was repaired in its own change the same day (FORK-042); it
calls the helper too, with `titleFrames: 0`, since its recorded input
passes the title itself.

**The Apple TV makes its icons with HDR Output off (2027-01-01).** With HDR
Output on, every render target has a half-float picture (`GL_RGBA16F`,
FORK-082). The in-process stage reads each capture back as bytes, which
OpenGL ES 3 refuses of a float target (error 0x0500), so every capture was
blank, the log said "empty/clipped icon 1" and the stage gave up on all 38:
the HUD kept names. HDR Output starts on in a new Apple TV install since
2026-12-20, so a first launch on a television with HDR met it. The owner's
installed game did not: it had made its icons before TV-006.
`gl_hdr_sync` (`port/fast3d/gfx_hdr.inl`), in its tvOS branch only, now also
asks that `portIconStageActive()` is false, so HDR Output waits until the
last icon is made, or the stage gives up, and then comes on by itself. Every
other target's code is unchanged: desktop OpenGL converts such a read.
The fault and the fix were found on the `upstream-1.1.0` branch (FORK-148,
`527cc01a`, the same lines), whose app the owner ran on their Apple TV on
2026-12-30: its log has 38 of 38 icons made in 8.7 seconds and HDR Output
coming on after them.
On `main`, `test_tvos_guards.py` passes and the tvOS device tree with video
compiles and links on the Mac. **Not tried:** `main`'s app was not installed
on an Apple TV, before or after this change, so neither the fault nor the
fix has been seen on a device from `main`. The simulator has no HDR Output
and cannot show either. The switch to half-float targets, one frame of 350
to 390 ms when FORK-082 measured it, now comes once, at the stage's end on
a first launch, not in play. The change costs one atomic read a frame on
tvOS and was not timed.

**Sources:** [cache](../port/fast3d/weapon_cache.cpp), [worker](../port/fast3d/weapon_worker.cpp),
[the browser's startup wait](../web/src/startup-wait.ts),
[the browser audit](../web/tools/icon-stage-audit.mjs),
[the audits' shared start](../web/tools/audit-startup.mjs) and
[Dam navigation](../web/tools/native-game-audit.mjs),
[the worker's sound](../port/src/audio_pc.c),
[format](../port/include/port_icon_cache_format.h),
[capture](../port/fast3d/gfx_sdl3.cpp), [renderer](../port/fast3d/gfx_pc.cpp),
[startup](../port/src/main.c), [HUD](../port/src/port_hud.c),
[guide](../scripts/port/weapon_icons.md),
[progress model](../port/src/port_icon_progress.c),
[tvOS progress screen](../port/src/port_tvos_progress.m).
**Validation:** Native generation rendered all 35 images with exact repeated
pixels in a Unicode cache folder. Reuse, corrupt-cache regeneration and
unwritable-folder fallback ran successfully on Windows. Regeneration matched
the prior cache byte-for-byte on this laptop; cross-GPU identity is not assumed.
The contact sheet was visually reviewed; an isolated gameplay audit of the
downloaded, attested ZIP also displayed the cached icons correctly. Codec/HUD tests cover malformed
cache cases and text layout without a cache. Python exporter tests passed.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 9) `weapon_cache.cpp`
and `weapon_worker.cpp` call SDL3: `SDL_IOStream` for the cache file, with
each read and write tested against the byte count, and the worker's copy of
the game takes `SDL3.dll` beside it. A hidden run of Facility with an empty
`GE_ICON_CACHE_DIR` and `GE_ICON_CACHE_FORCE=1` prepared all 38 icons, wrote
the cache and drew the weapon strip from it. The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-003, the Linux packages,
2026-12-29) `port/fast3d/weapon_cache.cpp` and
`port/fast3d/weapon_worker.cpp` include `<cstdio>` before SDL's header on
Linux. The 32-bit Linux release build, made on the branch for the first
time, did not compile them: `<algorithm>` reaches `pthread.h`, whose
`<sched.h>` is the game's `src/sched.h` on the include path, so `os.h`
declared `sprintf` as a C++ function before `stdio.h` declared it as a C
one. SDL2's `SDL.h` had included `stdio.h` first; SDL3's does not. The
include is under `#ifdef __linux__` because moving it for every platform
changed the 32-bit Windows program (48 bytes of code); with the guard
`compare_win32.py commits` finds that program identical in loaded code and
data. The x86_64 build did not need it.

On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 11) the Apple TV
makes its icons with HDR Output off. In the owner's sittings its icon screen
stood at 0 and went away with no icons. The second time its log was kept:
"empty/clipped icon 1", then OpenGL error 0x0500. HDR Output, on from the
first start since TV-006, gives every target a half-float picture, and the
stage reads its captures back as bytes, which OpenGL ES refuses of one, so
each capture was blank. `gl_hdr_sync` (`port/fast3d/gfx_hdr.inl`, tvOS only)
now holds HDR Output off while the stage draws and starts it after. The
simulator has no HDR Output; with every target made half-float there by a
temporary switch it failed with the same line and the same error, and not
with that line without. `main` has the same code, so a fresh install of its
app should fail the same way; the owner's had made its icons before TV-006.

The first try blamed a stray pixel, which was wrong for the Apple TV. That
change stays: a repeated capture no longer has to match to the byte.
`portIconSamePicture` (`port/include/port_icon_compare.h`) adds the
differences up and takes up to 1,024 steps of 255 in all, about one pixel
turned from black to white, as the same picture, and a refusal's log line
says how many values differ and by how much. It is for the Apple TV
simulator, whose software renderer draws a pixel or two differently from one
frame to the next, on `main` too. It does not cure it: two simulators made
all 38 icons once (with the stage's 60-second limit raised for the check),
and later runs were still refused at icon 1 by 348 values.
`test_icon_progress.sh` covers the rule at both widths.
