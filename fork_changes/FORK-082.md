# FORK-082 — Graphics: Tone Mapping, HDR Output and ray-traced Baked Lighting

**Status:** Implemented on 2026-11-14 and 2026-11-15 at the owner's request.
- **Built:** for Windows in an isolated worktree build.
- **Play-tested:** by the owner as `build_win/IronSights-Graphics.exe`, beside
  the main executable (which then held FORK-081's play-test build).
- **Committed and pushed:** to `main` on 2026-11-15 as `08af4e2`, after
  rebasing onto FORK-080 and FORK-081; first drafted as FORK-080 and
  renumbered when those two landed.
- **Browser (2026-11-15, at the owner's request):** ported, on by default in
  desktop browsers, and checked with private real-ROM captures in headless
  Chrome on this machine's GPU. See **Browser** below.
- **Not yet seen running:** Linux and Steam Deck (CI builds and packages
  them), Safari, Firefox and phones.
- **HDR Output** was not seen on an HDR display: this machine's monitor
  reports Windows HDR off.
- **macOS (2026-12-11, at the owner's request):** HDR Output on a Mac, made
  and checked on the owner's Mac with its built-in XDR display. Made on
  `macos/strict` (2026-12-12, at the owner's word), since its renderer
  files were strict tier. The gallery gate that kept it off `main` was retired on 2026-12-20
  ([FORK-022](FORK-022.md)), and the branch was merged with `main` that day
  to land there. See **HDR Output on macOS** below.
- **Apple TV (2026-12-12, at the owner's request):** HDR Output on an
  Apple TV with tvOS 26 or later, made and checked on the owner's Apple TV
  4K and Samsung television. Made on `macos/strict` (2026-12-20, at the
  owner's word) and merged with `main` with the macOS work, above. See
  **HDR Output on Apple TV** below.

Inherited behaviour: the renderer replays the N64 display lists through
OpenGL into an 8-bit target and presents with `SDL_GL_SwapWindow`. Room
lighting is the vertex colours in the level files; characters, props and guns
use the N64's directional lights. There was no grading, no HDR path and no
light baking.

**Defaults (2026-11-15, the owner's choice):**
- **On by default:** the Windows, Linux and browser builds start with Tone
  Mapping and Baked Lighting on and the Vibrant Look (its values are the
  slider defaults and the fresh midas.ini's), Gun and Hands on. HDR Output
  started off, and has started on in the Windows builds since 2026-12-19
  and in the Mac and Apple TV builds since 2026-12-20.
- **HDR Output was opt-in until 2026-12-19,** because it only runs while
  Windows HDR is on and its presenter had not been seen on an HDR display.
  See **HDR Output on by default** below.
- **Touch devices in the browser** start with Tone Mapping and Baked
  Lighting off (`browserTouchGraphicsDefaults`): phones and tablets render at
  their full pixel density on weaker GPUs. One tablet has been measured
  (2026-12-05, FORK-120): the owner's iPad draws its 2360x1364 landscape
  picture at 60 frames a second with both off, and at 11 to 20 with both on
  under the Vibrant Look. Both rows stay on the Graphics page; a touch
  player who turns Tone Mapping on and gets a slow picture is told once
  (FORK-120).
- **Xbox:** both stay off, untested.
- **Capture runs:** every run with `GE_WINDOW` set (audits, the review gallery,
  weapon icon export) starts with both off (`portGraphicsCaptureDefaults`,
  called by `videoLoadConfig` before the ini is read), so captures stay
  comparable with stock unless their own midas.ini turns them on. Since
  2026-12-19 it turns HDR Output off as well, so a capture on a desktop
  with Windows HDR on does not draw into float targets.
- **Existing midas.ini files keep their saved values.** Earlier in the day all
  of these defaulted to off.

**HDR Output on by default (2026-12-19, the owner's request).** The owner
asked for HDR on by default in every build. HDR Output exists only in the
Windows builds (x86 and x64): the presenter is DXGI, and the rows are
compiled out everywhere else. So `PORT_HDR_OUTPUT_DEFAULT`
(`port/include/port_graphics.h`) is 1 under `_WIN32` without `GE_XBOX`,
the condition that compiles the rows in, and 0 in every other build, and
the fresh `midas.ini` (`port/src/video.c`) writes that figure.
- **What a Windows player gets:** with Windows HDR on for the window's
  monitor, the scRGB presenter and float targets run from the first frame.
  With it off, nothing is drawn differently, and nothing is said at launch
  (the 2026-11-28 rule below); the log keeps its `HDR Output: monitor HDR
  ...` line. The monitor is checked every 120 frames, so turning Windows
  HDR on during play starts HDR Output without a visit to the menu.
- **Linux and the browser have no HDR output,** and the default stays 0
  there, where the key would only ever read "unavailable here". A build
  that gains a presenter turns the default on in the same macro.
- **macOS and Apple TV were written here as having none,** which was true
  of `main` that day. Both have a presenter on `macos/strict` (**HDR
  Output on macOS** and **HDR Output on Apple TV** below), made before
  this request reached that branch.
- **On in the Mac and Apple TV builds too (2026-12-20, the owner's
  word).** Asked whether the request covers them, with the Mac alone
  recommended, the owner said both. `PORT_HDR_OUTPUT_DEFAULT` is now
  `PORT_HDR_OUTPUT_AVAILABLE`: 1 in the Windows builds and in every Mac
  and Apple TV build but a comparison one, 0 elsewhere.
  - **What a Mac player gets:** a new install launches with the float
    window, and highlights go above white wherever the screen has
    headroom, which an XDR display always has and another gains as it is
    dimmed. On a screen with none the grade stays at white. A float
    window with anti-aliasing off differs from the 8-bit one by up to 3
    levels in 255 (**HDR Output on macOS** below), which every new
    install now has. The smoke benchmark measured HDR Output on as the
    faster setting on this Mac.
  - **What an Apple TV player gets:** on tvOS 26 or later with an HDR
    television, a new install asks the television for its HDR mode at
    launch (about two seconds of black with Match Dynamic Range on) and
    pays HDR Output's price, about 8 ms a frame in the heaviest scene.
    tvOS before 26, the simulator and a television without HDR stay as
    they were.
  - **The risk in this default, seen by the owner (2026-12-20):** an
    Apple TV with Match Dynamic Range off and an SDR Format. tvOS then
    leaves the television in SDR and the game cannot tell, so it still
    shows its HDR layer, scaled up by HDR Brightness. The owner set
    their Apple TV that way and the picture was blown out. With the
    Format back to an HDR one it looked right. With Match Content then
    turned on as well they saw nothing change when HDR Output was
    enabled, which is as expected if that means the television did not
    change mode: it was in HDR already (the reading here, not asked).
  - **Kept on all the same (the owner's word, that day).** Starting the
    Apple TV with it off was written and tested, and the owner chose on,
    with the row's help line warning instead: "Brighter highlights on an
    HDR television. Picture blown out? Turn on Match Dynamic Range or
    pick an HDR Format on the Apple TV." (`port/src/port_option_help.c`;
    the ini help and [the guide](../scripts/port/tvos.md) say the same).
    The first wording, 167 characters, was installed and the owner saw
    it cut: the box's three small lines ended in "..." after "the Apple
    TV's", its 141st character. This one is 127, and installed the same
    day the owner saw it whole, with no ellipsis. One other row's line is
    longer than what the box showed:
    Adaptive Triggers', 146 characters. A screenshot of the owner's
    Apple TV that day shows it whole on three small lines, so the
    limit is what the words measure, not a count of characters.
    (An earlier note here gave 179 as the
    longest line the box holds; that was the source line's length, key
    and all, not the text's.) The default is `PORT_HDR_OUTPUT_DEFAULT` in
    `port/include/port_graphics_render.h`, beside the rows, where
    `scripts/port/test_hdr_rows.c` now holds it for each Apple build.
    Telling an SDR television from an HDR one would need a probe of
    what tvOS reports in each state; none was made.
  - **Capture and benchmark runs are as before:** every harness that
    sets `GE_WINDOW` starts with HDR Output off (above), which is all of
    them on a Mac (`bench.py`, `late_load_audit.py`, the play harness,
    the platform check). `device-bench` on the Apple TV has no
    `GE_WINDOW`, so it now writes `hdr_output=0` unless `--ini` gives
    the key (`tvos_device_bench.py`, a new case in
    `test_tvos_device_bench.py`): its baseline stays the one measured.
    `device-smoke` plays the missions with what a player gets.
  - **Checks (2026-12-20):** `test_graphics.c`'s default failed first
    and passes (`test_ads.sh`); `macos_harnesses.sh` 63 passed, 2 skipped
    by name; the platform check has a new case, (p), a game with no HDR
    setting saved and without `GE_WINDOW`, which failed while it ran as a
    capture run and passes as a player's launch (16 of 16; its log has
    the float back buffer, the headroom and the extended range); the
    check app on the owner's Apple TV with no HDR setting saved logged
    `HDR Output on: the television is asked for an HDR mode; Match
    Content is on`.
- **Existing midas.ini files keep `hdr_output=0`:** the game writes every
  setting whenever one is saved, so a saved default cannot be told from a
  choice, and no migration was added. The row, F2, or Reset This Page on
  Graphics turns it on.
- **Capture runs** (`GE_WINDOW`) now start with HDR Output off as well
  (`portGraphicsCaptureDefaults`), so audits, benchmarks and the review
  gallery draw the same on a desktop with Windows HDR on. A run's own
  `midas.ini` can still turn it on.
- **Cost, measured** (2026-12-19, hidden runs, this branch's build with
  `hdr_output=0` against `=1` under the default preset, three repeats, on
  the i7-10870H and RTX 3070 Laptop, whose monitor reports Windows HDR
  off at a 270-nit peak):

  | Scenario | fps, off | fps, on | 1% low, off | 1% low, on |
  |---|---:|---:|---:|---:|
  | cradle-fight | 293 | 289 | 156 | 155 |
  | dam-walk | 314 | 315 | 158 | 164 |
  | temple-4p | 261 | 260 | 179 | 182 |

  Every difference is inside the runs' own range (1% to 15% of average
  fps). One profiled run of each (cradle-fight, `bench_profile.py`) puts
  0.011 ms a frame in `gfx_hdr_dxgi_display`, the monitor check: about
  1.3 ms once every 120 frames, which is its price on a display without
  HDR. The frame logs show no frame standing out at that interval (the
  slowest residue of 120 is 0.16 to 0.37 ms above the median with it on,
  0.22 to 0.42 ms with it off). `hdr_output=0` removes the check.
- **The presenter, forced** (`GE_HDR_FORCE=1`, the same session): each run
  logged `HDR Output: scRGB swap chain 1920x1080 (tearing allowed)` and
  drew 425, 492 and 358 fps on the three scenarios, 38% to 56% above the
  runs without it, with render and game time unchanged. A hidden window's
  GL swap costs more than the DXGI present, so this shows only that the
  float targets and the present are no dearer than GL's swap here; it is
  not a measurement on an HDR display.
- **Not done:** HDR Output on an HDR display. This entry still holds no
  record of one, and this machine's monitor has Windows HDR off, so what
  a player with Windows HDR on now gets by default has only been run
  forced on an SDR monitor (2026-11-15, and hidden today).
- **Checks (2026-12-19):** `test_ads.sh` (`test_graphics.c`: the default
  by platform, capture runs turning HDR Output off and leaving it alone
  without `GE_WINDOW`) passed at 32 and 64 bits in the `goldeneye` image.
  The 64-bit gate (`lp64_diagnostics.py gate`, `narrowing --check`,
  `unprototyped --check` over `gate`, `gate-video` and `gate-mingw`, and
  `lp64_pointer_types.py check`) passed there, and `lp64_casts.py check`
  and `lp64_overlays.py check --no-defects` on the host. The Windows
  build was made with `worktree_build.py`. `port_graphics.c` is a strict
  gallery input, so the review gallery was regenerated with that
  executable: 0 of 108 image cells changed, only the manifest's input
  fingerprints and the page.

**Iron Sights > Graphics**, a new subsection in both the Options
folder (`PORT_SHEET_IS_GRAPHICS`, `GE_MENU=zgraphics`) and the watch
(`PORTWATCH_IS_GRAPHICS`, appended after the System pages so earlier watch
page numbers stay put; the Control tab's `GE_WATCHPAGE` numbers move up by
one). All keys are `[display]`:

- **Tone Mapping** (`tone_mapping`, default 1 on Windows, Linux and desktop
  browsers) with seven sliders (all
  0-100% unless noted; 2026-11-15 after the owner found the first version
  darker than stock and asked for more pop and control):
  - **Brightness** (`tone_brightness`, 50-200%, default 150, the Vibrant
    value; 100 = stock): an exposure gain.
  - **Contrast** (`tone_contrast`, 50-200%, default 90): a power of 0.75-1.5
    around mid grey.
  - **Intensity** (`tone_intensity`, default 50): the share of the filmic
    highlight roll-off.
  - **Vibrance** (`vibrance`, default 80): more saturation for the
    less saturated colours.
  - **Clarity** (`tone_clarity`, default 60): local contrast - luminance
    against an edge-aware local mean, x1.3, limited to +-0.25 and faded
    toward black and white. The mean (`clarityMean`) takes 16 taps of the
    4x4 mip on rings of 8 and 18 px, each weighted by its likeness to the
    pixel (Gaussian range kernel, sigma 0.12 in gamma luminance).
    - **Halo fix (2026-11-15):** the owner saw an uncanny halo around the
      gun and hands. Captures traced it to Clarity, not Glow: its plain
      16x16 mip average included the dark gun, so the wall beside it read as
      brighter than its surroundings and was brightened further.
    - **Before:** with Glow off, Clarity brightened the band within 6 px of
      the gun, relative to the wall 20-40 px away, by about 10 levels of 255
      on Facility and 4 on Caverns. Glow alone added nothing there.
    - **After:** the pale band along the Facility barrel is gone; Caverns
      keeps a residual of about 3 levels.
    - **Texture detail:** the x1.3 gain keeps the boost away from the gun at
      82-123% of the old one (mean absolute difference from a 6 px box blur;
      Facility, Surface and Caverns).
    - **Browser:** the shader compiles and grades there too (headless Chrome
      on Facility, no WebGL errors).
  - **Sharpen** (`tone_sharpen`, default 50): contrast-adaptive sharpening of
    the 4 neighbours after AMD's CAS, strongest on flat mid-tone texture and
    backing off near clipping, so no halos.
  - **Glow** (`tone_glow`, default 100): a half-size bright pass (linear light
    above 0.4 luminance), mipmapped and sampled at four levels, added before
    the curve, so lamps, sky and flashes bleed a soft halo. With Gun and
    Hands on, its bright pass also reads the scene as it was before the guns
    (see the pale band fix below, 2026-12-03).

  The game emits G_NOOP 0x66 (`portGraphicsGradeTag`) in
  `maybe_mp_interface` (`bondview2.c`), after the first-person guns and
  before the watch, HUD and fades, and at the start of the cutscene branch.
  The renderer (`gfx_grade.inl`) copies the bound target into a mipmapped
  texture and draws the current viewport (one per player in split screen)
  back graded: the N64 image as gamma 2.2, sharpened, glow added, brightness
  and contrast applied, then the filmic curve mixed in by Intensity. The curve
  is an ACES fit on a highlight range recovered by an inverse Reinhard on
  luminance (white to 2.5x), exposure 0.53 so mid grey stays put, normalised
  to keep white. Below a luminance of 0.1-0.3 the curve gives way to the
  image (the brighter of the two), so shadows never sink. The first version
  used the plain curve at 50%, which darkened a quarter-bright pixel by about
  20%; GoldenEye's scenes sit mostly in that range. Vibrance and Clarity
  follow. In a Facility capture the mean brightness with the Natural values is
  115.6 against stock 115.7 (the first version was visibly darker). Menus,
  title screens and the watch are never graded.
- **Looks and colour grading** (2026-11-15, at the owner's request for
  presets with different feelings). Seven more grading sliders, applied after
  the curve:
  - **Saturation** (`tone_saturation`, 0-200%, default 100; 0 = black and
    white) and **Temperature** (`tone_temperature`, -100 cool to 100 warm,
    default 0), both in linear light. Temperature is white-balance gains of
    (1 + 0.25t, 1 + 0.04t, 1 - 0.3t) scaled to luminance 1.
  - **Split Tone** (`tone_split`, default 0) with **Split Colours**
    (`tone_split_colours`: teal / orange, green / gold, blue / amber, sepia):
    shadows toward one tint, highlights toward the other, brightness kept.
  - **Fade** (`tone_fade`): blacks lifted to 0.12 and white lowered 5%.
  - **Vignette** (`tone_vignette`): corners darkened up to 60%, by the view's
    own rect.
  - **Film Grain** (`tone_grain`): a hash per pixel and frame, strongest in
    mid tones.

- **Auto Exposure and highlight detail** (2026-11-15, after the owner found
  the snow on Surface washed out under Vibrant: Brightness 150 put it on the
  flat top of the curve, Glow 100 hazed it and Clarity faded out near white):
  - **Auto Exposure** (`tone_auto_exposure`, 0-100%, default 60) and
    **Adaptation Speed** (`tone_adapt_speed`, 25-400%, default 100), in
    `gfx_exposure.inl`.
  - **Metering:** the view is drawn into a 64x64 float buffer as luminance x
    weight (centre 1.5, edges 0.5), and its 1x1 mip gives the mean. The plain
    mean, not the log mean: measured on stock captures, the log mean put Dam
    at -5.6 stops and Surface at -1.9, letting dark textures dominate.
  - **Adaptation:** a 1x1 float per player view (ping-ponged, up to 4 in
    split screen) moves the adapted log2 luminance toward the meter at 2.5/s
    toward brighter scenes and 0.6/s toward darker ones, times the speed. A
    gap over a second resets it. Nothing is read back to the CPU.
  - **Exposure shift:** (key - adapted) stops, clamped to -2 .. +0.25 and
    scaled by the strength, multiplies Brightness. The key, log2 0.125, sits
    between the measured centre-weighted means of Dam, Bunker and Caverns
    (-4.1 .. -4.7) and Surface's snow (-1.5).
  - **Clarity in highlights:** it now fades only halfway toward white, so
    bright surfaces keep their texture.
  - **Glow ignores wide bright areas:** the bright pass needs a pixel above
    1.25x its 32x32 mip surroundings as well as above 0.4, so a whole
    snowfield no longer glows while lamps and sky edges still do. Since
    2026-12-03 the surroundings are the brighter of two readings, the scene
    before the first-person guns and after them (issue 15, below).
  - **Measured on isolated captures:** mean frame brightness, stock /
    Vibrant without Auto Exposure / Vibrant with it:
    - Surface: 139.0 / 161.8 / 122.6, the snow's shading and tracks visible
      again;
    - Bunker 1: 49.8 / 61.9 / 64.6;
    - Facility's first wall: 115.7 / 138.0 / 125.5.
  - **In the Looks:** both are part of every Look. Auto Exposure is 60 in
    Vibrant, 50 in Natural, Cinematic and Cold War, 40 in Noir, Muted and
    Warm Retro, and 25 in Dark; speed 100 in all.

  **Look** (`graphics_look`, default Vibrant; `port_graphics_looks.c`) sets
  all sixteen grading sliders at once:

  | Look | Brightness | Contrast | Intensity | Vibrance | Clarity | Sharpen | Glow | Saturation | Temp | Split | Colours | Fade | Vignette | Grain | Auto Exp. |
  | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
  | Natural | 100 | 100 | 50 | 50 | 25 | 25 | 25 | 100 | 0 | 0 | teal/orange | 0 | 0 | 0 | 50 |
  | Vibrant (the owner's settings) | 150 | 90 | 50 | 80 | 60 | 50 | 100 | 100 | 0 | 0 | teal/orange | 0 | 0 | 0 | 60 |
  | Cinematic | 105 | 115 | 70 | 40 | 35 | 30 | 40 | 100 | 0 | 40 | teal/orange | 0 | 30 | 0 | 50 |
  | Noir | 100 | 130 | 60 | 0 | 50 | 40 | 30 | 0 | 0 | 0 | teal/orange | 10 | 50 | 35 | 40 |
  | Muted | 100 | 85 | 40 | 0 | 15 | 20 | 0 | 70 | 0 | 0 | teal/orange | 25 | 10 | 0 | 40 |
  | Cold War | 95 | 105 | 50 | 20 | 35 | 30 | 20 | 80 | -40 | 40 | green/gold | 10 | 20 | 10 | 50 |
  | Warm Retro | 105 | 95 | 60 | 30 | 20 | 20 | 45 | 90 | 60 | 40 | sepia | 30 | 25 | 30 | 40 |
  | Dark | 75 | 120 | 60 | 30 | 40 | 30 | 30 | 90 | -10 | 0 | teal/orange | 0 | 50 | 10 | 25 |

  - **Tuning from captures:** the values were tuned from contact sheets of
    every Look on Facility and Dam. Warm Retro first read cool (its blue /
    amber shadows outweighed a weak Temperature), then olive with green /
    gold, which is why Temperature was strengthened and the Sepia pair added.
    Dark was deepened from brightness 85.
  - **Custom:** changing any grading slider (menu, hotkey or midas.ini) keeps
    the values and makes the Look Custom; values that match a Look again read
    as that Look, so the owner's existing settings load as Vibrant.
  - **Saving:** midas.ini writes `graphics_look` before the sliders.
  - **Tone Mapping:** the Look row and midas.ini leave Tone Mapping alone; the
    Insert hotkey also turns it on.
  - **Not in a Look:** HDR calibration and Baked Lighting.
- **HDR Output** (`hdr_output`, default 1 in the Windows builds since
  2026-12-19 and in the Mac and Apple TV builds since 2026-12-20, 0
  before and in every other build; **HDR Peak Brightness**
  `hdr_peak`, 400-2000 nits, default 1000; **HDR Paper White**
  `hdr_paper_white`, 80-480 nits, default 200), on Windows; since
  2026-12-11 HDR Output alone is also on macOS, by another route (**HDR
  Output on macOS** below), and since 2026-12-12 with a slider of its own
  there, **HDR Brightness** (`hdr_brightness`, 0-100%, default 75); since
  2026-12-12 both of those are on the Apple TV too (**HDR Output on Apple
  TV** below). The rows and keys are compiled out elsewhere and
  on the Xbox (`PORT_HDR_OUTPUT_AVAILABLE`, `PORT_HDR_NITS_AVAILABLE` and
  `PORT_HDR_BRIGHTNESS_AVAILABLE` in
  `port/include/port_graphics_render.h`, which replaced four copies of
  `defined(_WIN32) && !defined(GE_XBOX)`).
  - **Display:** while the window's monitor is in Windows HDR mode (checked
    every 2 s through DXGI), a DXGI flip-model R16G16B16A16_FLOAT swap chain
    (scRGB) presents the window instead of GL (`gfx_hdr_dxgi.cpp`; d3d11 and
    dxgi load at run time). GL draws its final frame into a shared D3D11
    texture through `WGL_NV_DX_interop2`.
  - **Float targets:** framebuffer 0 becomes an RGBA16F texture (its fbo
    stands in for GL's window in `framebuffers[0]`), and every other target,
    the MSAA resolve copies and the N64 AA textures allocate RGBA16F.
  - **Grade:** on a float target it skips the curve, so highlights go above
    paper white with a soft shoulder into the peak. The HUD, drawn afterwards
    at up to 1.0, sits at paper white.
  - **Present:** `gfx_hdr.inl` converts the gamma-encoded, paper-relative
    values to linear scRGB (x paper / 80) at swap.
  - **Fallback:** with Windows HDR off, or if the presenter fails, GL keeps
    presenting and a console message says why. `GE_HDR_FORCE=1` runs the
    presenter on an SDR monitor for audits.
  - **No message at launch (2026-11-28, owner's request):** with HDR Output
    saved on, `portGraphicsTick` keeps the renderer's first verdict off the
    screen (the log's `HDR Output: monitor HDR ...` note still records it),
    so a launch on an SDR display no longer shows "turn on HDR in Windows
    display settings". Turning HDR Output on in the menu or with F2, and the
    monitor leaving HDR mode during play, still show the message. Under
    LP64-006's `--profile all` this also took `HDR Output (unavailable
    here)` off a Linux comparison build's first pictures, so Jungle's `all`
    picture pins were measured again (FORK-089, 2026-11-28). That change left
    `test_graphics.c` expecting the old behaviour: its first
    `portGraphicsTick` calls, which run after the HDR hotkey has turned HDR
    Output on, now count as the launch verdict and stay quiet, so
    `test_ads.sh` stopped at `noclipPopups == 1` (line 130) at both widths
    from `b9137b01` on. The test now checks both halves: those first ticks show
    nothing, and HDR Output turned off and on again on an SDR display shows
    the note once. `test_ads.sh` passes again at 32 and 64 bits (2026-11-28).
- **Baked Lighting** (`baked_lighting`, default 1 on Windows, Linux and
  desktop browsers; **Lighting Strength**
  `baked_lighting_strength`, 25-200%, default 100):
  - **Capture:** `load_bg_file` already loads every room once at stage start
    (`bgRoomCalcBB`). `portBakeCaptureRoom` copies each room's vertices
    (room-bounds space, the file colours) and walks its opaque and translucent
    lists (G_VTX slot cache, G_TRI1, G_TRI4). Opaque triangles become
    occluders; both kinds feed area-weighted vertex normals, whose winding was
    confirmed to face out (flipped, about 1,000 vertices on Dam and Facility
    came out almost black).
  - **Bake:** `port_baked_trace.c` builds a BVH and casts 64 cosine-weighted
    rays per vertex up to 220 world units (scaled by the level scale) on SDL
    worker threads (CPU count - 2, at most 8). Where threads are unavailable
    it runs 4 ms slices per frame.
  - **Result:** occlusion (weight 1 - t / radius, strength 0.85) darkens; the
    gathered colour of nearby surfaces tints but adds no brightness. Adding
    gathered light was tried first and brightened Facility by 54% on average,
    because the file colours already contain the level's light.
  - **Timing and apply:** a bake takes about 0.4 s on Dam and Facility here
    (21,722 and 25,493 vertices). Until it finishes the level keeps its own
    colours; then loaded rooms are rewritten, and rooms streaming in take the
    result in `bgLoadRoomModelData` (before the shot-light redarken, so a
    shot-out light still darkens on top). Finishing shows nothing on screen
    (2026-11-28, owner's request: the green `Baked Lighting: ready (N
    vertices, M ms)` notice at every mission start is gone); the log's
    `bake: ...` line records it. That holds in every build, the comparison
    build (`GE_COMPARE`) included, whose `Baked Lighting: ready (N
    vertices)` line went the same day at the owner's request; its `all`
    profile's picture pins were measured again (LP64-006's
    `lp64_equiv_expected.txt`, see FORK-089). The Baked Lighting hotkey
    still reports.
  - **Strength and off:** strength blends file colour to bake in linear
    light, so changing it needs no new bake. Off writes the file colours back.
    Each rewrite reapplies the room's shot-out lights and drops the room
    cache's copy.
  - **Tuning env vars:** `GE_BAKE_RADIUS`, `GE_BAKE_RAYS`, `GE_BAKE_AO`,
    `GE_BAKE_BOUNCE` and `GE_BAKE_THREADS`. `GE_BAKE_DEBUG=1` shows the
    occlusion and tint on white. `stderr` logs one `bake:` line with the
    vertex and triangle counts, radius, mean brightness ratio and time.
- **Gun and Hands** (`graphics_viewmodel`, default 1). On: the grade runs
  after the guns, hands and arms, and Baked Lighting sends a probe (G_NOOP
  0x67, `portGraphicsViewmodelTag`). The probe is 64 rays from the eye
  against the bake, giving the surroundings' baked/original ratio, a little
  occlusion and their tint. The renderer multiplies the computed vertex
  colour of every draw in the `portHudViewmodelTag` span by it. With Glow
  above 0 the same function first sends G_NOOP 0x66 with 1 in its low bits,
  at which the renderer records Glow's surroundings before the guns (the
  pale band fix below). Off: the grade runs before the guns and neither is
  sent.

**Hotkeys:** ten appended bind actions (`PORTACT_TOGGLE_TONE_MAPPING` ..
`PORTACT_GRAPHICS_LOOK_NEXT`, `PM_PORT_LAST` +43):

| Action | Key |
| --- | --- |
| `toggle_tone_mapping` | F3 |
| `toggle_baked_lighting` | F4 |
| `toggle_hdr_output` | F2 |
| `toggle_graphics_viewmodel` | F7 |
| `graphics_compare` | F11 (F8 in the browser) |
| `graphics_slider_next` / `graphics_slider_prev` | Home / End |
| `graphics_slider_up` / `graphics_slider_down` | Page Up / Page Down |
| `graphics_look_next` | Insert |

The four slider keys (added 2026-11-15 at the owner's request, so every slider
can be tuned at run time) pick one of the page's sliders - the sixteen Tone
Mapping and grading sliders, Lighting Strength, and on Windows HDR Peak Brightness and HDR Paper
White - and step it by its menu step, clamped rather than wrapped. Each press
shows the slider's name and value, noting when its feature is off or a limit is
reached; a change saves. Home, End, Page Up and Page Down were free outside the
console. Pads ship unbound. They are taken every frame, menus included, in
`portStateInput`. Each toggle saves like its menu row and shows a console
message (`portConPrintf`). Compare splits the graded view (left stock, right
graded) and is not saved. They are listed in Controls (`sBindsAllExtra`).

**Arm rendering contract:** the owner asked for these features to reach the
gun, hands and arms. `scripts/port/arm_rendering.md` records the exception:
final colour only (the full-view grade, and one multiplier on the computed
shade inside the viewmodel span); vertices, UVs, alpha, triangles, materials,
depth and the native render setup are unchanged, and with the features off
(their default) the viewmodel draws as before.

**Hooks in upstream-owned files:**
- `bg.c`: `portBakeLevelBegin` / `portBakeLevelLoaded` around the
  `bgRoomCalcBB` loop, `portBakeCaptureRoom` in `bgRoomCalcBB`,
  `portBakeApplyRoom` after the room's vertices load, and
  `portBakeLevelUnload` in `cleanup_rooms`.
- `bondview2.c`: the grade and viewmodel tags around
  `gunRenderFirstPersonGunModels`, and the grade tag in the cutscene branch.
- `gfx_pc.cpp`: decodes 0x66 / 0x67 and scales the viewmodel's vertex shade;
  before grading it applies the game's pending viewport and scissor
  (`gfx_sync_viewport_scissor`, extracted from the per-draw state code), so
  the grade covers the player's view whatever GL was left on. A 0x66 with 1
  in its low 24 bits is tested first: it flushes, applies the same viewport
  and scissor and calls `grade_surround` (Glow's reading before the guns).
- `gfx_opengl.cpp`:
  - the float colour format, `framebuffers[0]` swap and HDR sync;
  - the `grade` and `grade_surround` entries in `gfx_opengl_api` and
    `gfx_rendering_api.h` (the second is last in the table; a backend
    without it leaves NULL);
  - a fix: `resolve_msaa_color_buffer` rebinds the current target's fbo; it
    used to bind its index, which only worked while that was 0.
- `gfx_sdl2.cpp`: skips `SDL_GL_SwapWindow` while DXGI presents.
- `port/web/state.c`: the browser's `portStateFrame` calls
  `portGraphicsFrame` (hotkeys and Baked Lighting's slice).
- `web/src/browser-settings.ts`: touch defaults and the one-time desktop
  migration (browser build only).
- `CMakeLists.txt`: the `ge_hdr_dxgi` object library, built without the
  game's include directories, which collide with the Windows SDK headers.
- `front.c`, `port_watchpages.c/.h`, `port_options.c`, `joy_port.c`,
  `input_pc.c`, `video.c` (default ini), `port_option_help.c`,
  `tools/midas_ini_help.txt`, README.md and AGENTS.md (the subsection list).

**Pitfall found:** in files compiled with the game's include directories,
`powf` is not the hosted one (`powf(1, 2.2)` returned 16481, which turned
baked rooms black). The bake's float maths therefore lives in the SDL-only
`port_baked_trace.c` (`portBakeLinTable`, `portBakeEncode`, `portBakeSqrt`).

**Seams (2026-11-15):** the grade turned the level's inherited seams
(T-junction gaps that show the sky behind a room) from dark navy into bright
cyan lines that the owner took for a regression. FORK-086 now hides them on
Dam by drawing the ground below the horizon dark (its first fix, a grown
backing copy, is off by default since 2026-11-28); the grade is unchanged.

**Input:** the eight rows are ordinary option rows, so every supported input
(keyboard, mouse, gamepad, browser touch) changes them. The hotkeys are
keyboard by default and bindable to a controller; browser touch has no way to
press them and gets no overlay control. This is deliberate: they are a review
aid, and every setting they flip is a menu row touch can reach.

**Since FORK-130 (2026-12-11):** each of the grade's mip chains is built
only as far as a shader reads it (`gl_grade_mips` in `gfx_grade.inl` sets
`GL_TEXTURE_MAX_LEVEL` before `glGenerateMipmap`): the copy to level 5
with Glow on and 2 without, or to the level Auto Exposure's meter reads
when that is deeper; the glow target to level 4; the copy from before the
gun to level 5. A shader that reads a deeper level raises the constants
beside it. The pass's GPU time fell 14 to 18% (0.56 to 0.48 ms on Dam,
1.41 to 1.16 with four views) and every compared frame was identical;
`GE_GRADE_MIPS=0` builds whole chains as before. `GE_EXPOSURE_DT=<seconds>`
gives Auto Exposure a fixed step so that two runs' pictures can be
compared. [FORK-130's experiments page](FORK-130/experiments-2026-12-11.md)
has the figures.

**Sources:**
- settings, hotkeys and tags: [header](../port/include/port_graphics.h),
  [renderer state](../port/include/port_graphics_render.h),
  [module](../port/src/port_graphics.c), [Looks](../port/src/port_graphics_looks.c);
- Baked Lighting: [level side](../port/src/port_baked_light.c),
  [ray tracer](../port/src/port_baked_trace.c),
  [shared header](../port/src/port_baked_light.h);
- renderer: [grade](../port/fast3d/gfx_grade.inl), [Auto Exposure](../port/fast3d/gfx_exposure.inl),
  [HDR GL side](../port/fast3d/gfx_hdr.inl),
  [DXGI presenter](../port/fast3d/gfx_hdr_dxgi.cpp);
- tests: [settings and tags test](../scripts/port/test_graphics.c) (in
  `test_ads.sh` through `test_noclip.c`), the
  [ray-tracer test](../scripts/port/test_baked_trace.sh) with its
  [SDL shim](../scripts/port/sdl_shim/SDL3/SDL.h) (CI; headless builds also compile
  `port_baked_trace.c` against it, FORK-089), and the hotkey routing in
  `test_state_input.c`;
- [capture audit](../scripts/port/audit_graphics.ps1): isolated copy, `-Set`
  ini overrides, `-Auto` presses, `-Visible` / `-ScreenAt` desktop grabs for
  HDR.
- [browser capture audit](../web/tools/graphics-audit.mjs) (`bun run
  audit:graphics`): one Chrome profile, per-case midas.ini and stage, canvas
  captures, bake time, GL timings and the F3 / F8 keys.

**Checks (2026-11-14):**
- **Passed:** Windows build; `test_ads.sh`, `test_states.sh`,
  `test_wardrobe.sh`, `test_baked_trace.sh`, `test_settings_placement.py`,
  `settings_placement.py` and `bun scripts/bright-builds-check.ts all`.
- **Isolated captures on Dam and Facility:**
  - stock, Tone Mapping, Baked Lighting and both;
  - hotkeys pressed mid-run, which saved to the copy's midas.ini and showed
    their messages;
  - Compare's split, which graded the gun and hand on the right while the HUD
    stayed stock;
  - forced HDR Output toggled on, off and on, which created the swap chain
    twice and ran to the frame limit without GL errors.
  - The first forced run showed only one triangle of the frame: the HDR
    program's setup had left its VAO bound and the renderer overwrote its
    attribute. Both new programs now restore the bindings. The rerun's window
    was hidden behind the owner's fullscreen game, so the full HDR frame and
    GL presenting again after the swap chain is released were not seen.
- **Review gallery (2026-11-15, after the rebase):** regenerated with the
  isolated worktree executable. 0 of 108 image cells changed, as expected
  with capture runs starting with Graphics off; the manifest's source
  fingerprint updated.
- **Rerun on the rebased sources:** the Windows build, `test_ads.sh`,
  `test_states.sh`, `test_baked_trace.sh`, `test_wardrobe.sh`, `test_hud.sh`,
  both settings-placement checks and the Bright Builds checks passed.
  `test_web_touch.sh` needs `emcc` and was not run.
- **Linux and Steam Deck (2026-11-15):**
  - **CI:** the `linux` job built and packaged commit `1fd99a0`, Native
    build 267.1, including `Iron-Sights-steamdeck-i686.zip`. Its smoke tests
    launch the packages for crash reporting, not rendering.
  - **Local build:** the same sources would not build in the `goldeneye`
    image. That image's GCC 13 rejects the pre-existing `gfx_shiny.cpp`
    (`src/sched.h` shadows `<sched.h>`), the reason CI uses its pinned
    `midas-linux-release` image.
  - **Headless render:** running build 267.1's Linux package under Xvfb with
    Mesa llvmpipe could not open a 32-bit GL window ("Couldn't find matching
    GLX visual", through GLX and EGL, with bundled or system X libraries),
    while 64-bit `glxinfo` worked. Graphics on Linux is therefore built but
    not yet seen; the owner's Steam Deck play-test of build 267.1 is the
    check.
  - **Steam Deck input:** the Deck has no keyboard, so the hotkeys need
    Steam Input to map buttons to their keys (or pad binds in Controls); the
    menu rows work with the controller.
- **Browser (2026-11-15):** see **Browser** below.
- **Not done:** HDR on a real HDR display; Graphics running on Linux; Safari,
  Firefox and phones.

**Fix: the Dam ending darkened all but a square (2026-11-15, reported by the
owner).**
- **Symptom:** during Dam's bungee fall and outro, at 1920x1080, the whole
  view lost the grade (read as darker under Vibrant) except one square near
  the bottom left.
- **Cause:** the grade took the player's view from GL's current viewport.
  Richer Reflections' level cube (FORK-066, `gfx_envcube.inl`) renders its
  six 128x128 faces in a 3x2 atlas mid-frame. It marks the game's viewport
  to be re-applied by the next draw but leaves GL on its last cell (256, 128,
  128x128). In play the gun and hands draw before the grade and restore it;
  the Dam outro hides the weapons, so nothing drew in between and only that
  cell was graded. It happens wherever the cube renders and no draw follows
  before the grade.
- **Evidence:** a temporary log in an isolated outro capture (spawned in the
  bungee room, reflections on, 1920x1080, 60 and 120 Hz) showed the grade
  receiving viewport 256 128 128 128 of 1920 x 1080 on every logged outro
  frame, the reported square's position; in normal play it never happened.
  With the fix, the same run logged no small viewport.
- **Fix:** the 0x66 handler applies the game's pending viewport and scissor
  before grading.

**Fix: a pale band on snow beside the gun and hand (2026-12-03,
[issue 15](https://github.com/pRizz/Iron-Sights/issues/15), reported on
2026-11-20).** Implemented and measured in a worktree build on Windows and
in a browser, then installed as the owner's main executable for a play-test.
The owner approved it for `main` on 2026-12-03.
- **Symptom:** on Surface, the snow next to the pistol, hand and arm was
  paler than the snow around it, a band that followed their outline. Project
  Midas 1.0.2b does not show it.
- **Reproduction:** `audit_graphics.ps1 -Stage surface -Resolution 1920x1080
  -Set tone_mapping=1,baked_lighting=1 -Env GE_SPAWNLOOK=180,15`, frame 860
  of 900 (a capture run starts with both settings off, so the run's own
  midas.ini turns them on). On row 760, in 6-pixel cells to the right of the
  barrel, the snow's 8-bit luminance read 233 234 227 224 228 232 236 236;
  with `tone_glow=0` it read 221 215 205 211 214 214 219 221. The band was
  also gone with `graphics_viewmodel=0`. Clarity, Sharpen, Auto Exposure and
  the MSAA level made no difference.
- **Cause:** Glow's bright pass takes a pixel as a light source when it is
  above 0.4 luminance and above 1.25x its surroundings, the 32x32 mip average
  of the scene copy. With Gun and Hands on (the default) that copy is taken
  after the guns, so the dark gun, hand and arm were part of the average.
  They pulled it down in the blocks they covered, the lit snow in those
  blocks passed the 1.25x test, and it glowed.
- **Fix:** the surroundings are now the brighter of two averages, the scene
  before the guns and the scene after them.
  - `portGraphicsViewmodelTag` (`port_graphics.c`), which runs before
    `gunRenderFirstPersonGunModels`, sends G_NOOP 0x66 with 1 in its low
    bits when Tone Mapping, Gun and Hands and Glow are on; it is not sent
    during the weapon icon export. Baked Lighting's probe (0x67) follows as
    before.
  - `gfx_pc.cpp` flushes, applies the game's viewport and scissor and calls
    the backend's new `grade_surround` entry.
  - `gfx_opengl_grade_surround` (`gfx_grade.inl`) copies the bound target
    (resolving it when multisampled) into a second scene copy and builds its
    mips. It copies the player's view and 64 pixels around it, which the
    averages along the view's edge reach into; in split screen every view
    takes its own reading.
  - The bright pass samples level 5 of both copies and takes the larger. In
    a block no gun reaches the two are the same pixels, so nothing else in
    the picture moves. A muzzle flash or a pale sleeve still counts in its
    own surroundings (the later average), so it does not start glowing.
  - The second copy has the target's size and format with mips (8 to 11 MB
    at 1920x1080 in RGB8). It is made at the first reading after the grade
    has compiled its programs, as the grade makes its own copy at its first
    frame.
  - Only the state touched is saved and restored (viewport, both framebuffer
    bindings, the scissor test, one texture binding), read through the state
    shadow: a run with `GE_GLSHADOW_CHECK=1` answered 23,352 queries from
    memory with 0 mismatches.
- **Not changed:** the snow just below Surface's dark tree line still glows
  a little. There the trees, which are part of the scene, lower the average:
  that is the test working as designed.
- **Result** (the reproduction above, same cells): 220 215 205 207 212 216
  221 218, within 4 levels of Glow off, at MSAA 0, 2 and 4. Fixed-tick
  captures of Dam and Bunker 1 at frame 1450 are pixel-identical to the
  build before the change; Facility's differs by at most 1 level (mean
  -0.01).
- **Tried and dropped:**
  - Taking the surroundings as the larger of the 32x32 average and the
    fourth brightest of eight taps on a ring a quarter of the view's height
    away. It needed no second reading but only weakened the band (about 250
    to 242 at its brightest), because the lit snow was a strip narrower than
    the ring.
  - Shrinking the scene to 1/32 size in three blits (4, 4 and 2 to 1)
    instead of building mips. It fixed the band but cost more (below), and
    its averages sampled a sixteenth of each block, so it needed a 5%
    margin to keep the rest of the picture still.
- **Cost** (`bench.py run --smoke`, the build before against this one, three
  runs each; i7-10870H, RTX 3070 Laptop, 1920x1080 visible window, 2x MSAA,
  with a temporary preset of `tone_mapping=1` and `baked_lighting=1` that is
  not committed, since a benchmark run starts with both off):

  | Scenario | Average fps before | after | Median frame ms before | after | Render ms before | after |
  |---|---:|---:|---:|---:|---:|---:|
  | cradle-fight | 512 | 498 (-3%) | 1.11 | 1.14 | 1.05 | 1.07 |
  | dam-walk | 783 | 740 (-5%) | 1.08 | 1.18 | 0.54 | 0.54 |
  | temple-4p | 450 | 405 (-10%) | 2.17 | 2.41 | 0.94 | 0.96 |

  - The runs' own range was 3 to 5%, so Cradle is within the noise, Dam is
    at its edge and four-player Temple is beyond it: about 0.06 ms a view of
    an unpaced frame.
  - **This is the feature's price.** It is paid only with Tone Mapping, Glow
    and Gun and Hands all on; `tone_glow=0` or `graphics_viewmodel=0` (the
    Graphics page's Glow slider and Gun and Hands row) turns it off, and
    with either off no tag is sent.
  - **Where it goes:** the time is the GL driver's, per step and not per
    pixel. One build with a temporary switch, three runs each, four-player
    Temple / Dam: the tag and flush alone -2% / -1% (noise); with the copy
    -8% / -2%; with the copy and the mip build -11% / -4% (this fix); the
    copy and one shrinking blit -11% / -4%; the copy and three blits -18% /
    -8%. A profiled run of each build on Temple (`bench_profile.py`,
    inclusive ms a frame over all threads) gave `nvoglv32.dll` +0.505 and
    `gfx_run` +0.222; no game function moved by more than 0.03.
  - A multisampled target cannot be read without resolving it, so one copy
    is the least a reading before the guns can cost; the mip build is the
    one step added to it.
- **Browser:** a local `web_build.py video` build with a temporary switch
  that skipped the reading (not committed), so one build gave both sides.
  - **Render ms** (`bench-audit.mjs`, headless Chrome, ANGLE on Direct3D 11
    on the same RTX 3070, 1280x960 canvas, the same preset, three runs
    each), reading skipped / on: Dam 1.50 / 1.51, four-player Temple 2.80 /
    2.79; average fps 86 / 86 and 75 / 75. No cost was measurable there.
  - **The band:** the graphics audit's Surface capture with
    `GE_SPAWNLOOK=180,15` at 1920x1080. Skipped: the snow beside the gun
    read 239 to 253 and the glow spilled onto the gun (34 to 66 where it is
    otherwise 0 to 12). On: 207 to 224, and no WebGL error was logged. At
    the audit's own 1280x960 the band did not show either way.
- **Late loads:** `late_load_audit.py --stage surface --stage dam` with both
  settings on, for both builds, then `--compare`: the same 435 and 1,545
  late events, no shader compiled during play.
- **Comparison builds:** the picture digest's wrapper
  (`port_gfx_digest.cpp`) lists every renderer entry, so it gains
  `grade_surround`, hashed into its `post` sum like the other passes. A
  `--profile all` picture digest therefore differs from one made before
  this change.
- **Tests:** `test_graphics.c` (in `test_ads.sh`) checks the tags: two
  (0x66000001, then the probe) with Glow and Baked Lighting on, the first
  alone with Baked Lighting off, the probe alone with Glow 0, and none with
  Tone Mapping off, with Gun and Hands off or during the icon export. `test_gfx_digest.cpp`
  checks that the new entry is wrapped, changes `post` alone and is not
  drawn under `GE_GFXDIGEST_NODRAW`.
- **Checks:** `test_ads.sh` and `test_gfx_digest.sh` at 32 and 64 bits in
  the `goldeneye` image; the 64-bit gate there (380 and 423 files compiled,
  0 failed; 0 narrowings; the unprototyped and pointer-type lists
  unchanged) over the headless and video trees, the MinGW tree left to CI;
  `lp64_casts.py check`, `lp64_overlays.py check --no-defects`,
  `test_gl_queries.py` and the standards check on the host.
- **Review gallery:** regenerated with the worktree's executable; 0 of 108
  image cells changed, and the manifest's source fingerprint and the page
  were updated.
- **Not done:** Linux and Steam Deck (CI builds and packages them); HDR
  Output's float target, which takes the same path with an RGBA16F copy but
  was not seen on an HDR display.

**Browser (2026-11-15, at the owner's request to bring Graphics to the web
build).** The first browser build compiled the Graphics code with it off by
default and never ran it; bringing it up found four gaps:
- **No per-frame work:** the hotkeys, `portGraphicsTick` and Baked Lighting's
  slice ran from `portStateInput`, which only the native suspend-point frame
  (`portStateFrame`) calls; the browser's `port/web/state.c` stubs that
  frame out. The three now live in `portGraphicsFrame` (`joy_port.c`), called
  from `portStateInput` natively and from the browser's `portStateFrame`, so
  in the browser the bake never started and no hotkey worked before.
- **Black grade under MSAA:** the grade copied the target into an RGBA8
  texture. Desktop GL converts the RGB8 MSAA buffer while resolving; GLES and
  WebGL resolve only between identical formats (`GL_INVALID_OPERATION`, a
  black scene). The copy now takes the target's format: RGB8, or RGBA16F
  under HDR Output.
- **Bake time:** the browser has no threads, so the bake runs in 4 ms slices
  per frame: 4.1 s wall on Surface (14,697 vertices), 6.2-7.0 s on Dam
  (21,722) and 7.1 s on Facility (25,493), finished before control in every
  capture. The `bake:` line's time is wall time in this mode (it read 0 ms
  before).
- **Keys:** the browser keeps F11 (fullscreen) and F2 (the launcher's
  Controls), so Compare defaults to F8 there; `undo_load`, F8 natively, is
  unbound in the browser, which has no suspend points. The other hotkeys
  work as on Windows. The Graphics page help names F8 in the browser.
- **Weapon icons:** the first-launch icon stage (FORK-019) renders guns in
  Dam and reads them back. Its pixels are drawn after the grade, so they were
  never graded, but the grade, the viewmodel probe and the bake all ran
  during it. While the export runs (`portWeaponExportEnabled`, also the
  native icon helper) no grade or probe tag is sent and the bake does not
  start.
- **Defaults and migration:** `PORT_GRAPHICS_ON_DEFAULT` is now 1 in the
  browser. The launcher (`web/src/browser-settings.ts`) starts touch devices
  with both off. Browsers that ran the first build saved `tone_mapping=0` and
  `baked_lighting=0` with every other setting; on desktop the launcher drops
  that pair once (`browserGraphicsDefaultMigration`, remembered in
  `localStorage` as `midas-graphics-default-v1` after the save flush), so the
  new default applies. A later choice is kept. HDR Output does not exist in
  the browser.
- **Captures** (`bun run audit:graphics <rom> <out> [origin] [cases]`,
  `web/tools/graphics-audit.mjs`; private, not committed): one Chrome profile
  prepares the weapon icons, then each case reloads the cartridge into Dam,
  Surface or Facility with its own midas.ini at 1280x960 with 2x MSAA.
  Results with `MIDAS_ANGLE=d3d11` (ANGLE on the RTX 3070):
  - Vibrant, Noir and the build's defaults render graded with Auto Exposure
    (Surface's snow keeps its texture), the bake finishing before control;
  - F3 saved `tone_mapping=0` and `=1` and showed its message; F8 showed the
    split; no WebGL or page errors in any case;
  - the game's GL submit time per frame rose by about 0.5-2 ms with Vibrant
    (Dam 6.6 to 8.4 ms, Surface 11.5 to 11.9 ms at a matching point); frame
    rates, 30-44 fps in headless Chrome with or without Graphics, are
    throttled by the capture itself and say nothing about play;
  - the audit holds each key for 150 ms: the game samples held keys once a
    frame, and Playwright's instant press was missed.
- **Checks:** web typecheck and the 265 web unit tests (three new ones for
  the touch defaults and the migration); `test_ads.sh` (the icon-export tag
  case), `test_states.sh` (`portGraphicsFrame`), `test_baked_trace.sh`,
  `test_hud.sh` and `test_wardrobe.sh` in the `goldeneye` image; the Windows
  build; the settings placement check; the review gallery, regenerated with
  the isolated worktree executable (0 of 108 image cells changed, the
  manifest's source fingerprint updated).
- **Not done:** Safari, Firefox, phones and tablets (the reason touch starts
  with both off); the WEB-006 block in `scripts/port/web_target_progress.md`
  records the browser evidence and next action.

**HDR Output on macOS (MAC-007, 2026-12-11, at the owner's request).** The
macOS plan had HDR as a non-goal; the owner asked for it on a Mac with an XDR
display and accepted a plan for it the same day
([the macOS plan](../scripts/port/macos_plan.md), MAC-007).

- **For a player:** Graphics > HDR Output and F2 are on the Mac, in both
  menus, default off. With it on, graded highlights show brighter than
  white as far as the screen has headroom: always on an XDR display, and on
  another as it is dimmed. HDR Peak Brightness and HDR Paper White stay
  Windows' (macOS sets white by the screen's brightness and gives no nits;
  a call made in drafting, the owner's to correct). The owner did correct
  the half of it that left the Mac no slider: **HDR Brightness**, below,
  since 2026-12-12. First turned on in
  play it shows "HDR Output: On (starts when the game is next launched)";
  a game launched with it on switches it off and on in play. On a screen
  with no headroom it says "(this display has no HDR headroom)". Not on
  Apple TV, and not in a comparison build.
- **Route:** no second presenter. A game launched with `hdr_output=1` asks
  SDL for a 16-bit float back buffer (`SDL_GL_FLOATBUFFERS`; the context
  list is tried again without it if none comes). The renderer's float
  targets and grade are the Windows ones. The pass at swap
  (`gfx_hdr.inl`, under `__APPLE__`) copies the frame into the window's
  back buffer as it is, upright and gamma-encoded, and has SDL swap. macOS
  shows values above 1 brighter than white while the layer behind the
  window's view has `wantsExtendedDynamicRangeContent` on
  (`port/src/port_macos_edr.c`, sent from C through `objc_msgSend` on the
  main thread, each message checked against the running system first).
- **Peak:** the grade's peak is the screen's headroom now, less the part
  HDR Brightness gives the whole picture (all of it at 0%)
  (`NSScreen.maximumExtendedDynamicRangeColorComponentValue`), read by the
  main thread once a pass of the event handling while HDR Output is on and
  handed to the render thread through atomics. It follows the brightness
  setting; at headroom 1 the shoulder ends at white. The display check is
  the screen's potential headroom above 1, asked every 120 frames as the
  Windows check is.
- **Measured, and what each decided** (macOS 27.2.1, M4 Max, the built-in
  XDR display, Homebrew SDL2 2.32.10, GL "4.1 Metal"; throwaway programs
  and visible 10 s runs of Dam, not kept):
  - `SDL_GL_FLOATBUFFERS` alone gives a float back buffer with 16 red
    bits; 3.0 written reads back 3.0.
  - NSView's `wantsExtendedDynamicRangeOpenGLSurface` works only when set
    before the view's OpenGL surface is first made: set 1.5 s later the
    screen's headroom stayed 1.20, also with the context updated, and
    with its drawable cleared and set again. The layer's switch set at
    1.5 s raised it to 4.00 within 1.5 s. So the game uses the layer's.
  - Switching the layer's off did not lower the headroom while the window
    stayed open (4.00 held for 7 s); it fell within a second of the
    window closing. Nothing above white is drawn then.
  - With HDR Output on, the first visible run showed a black window while
    the back buffer, read back before the swap, held the frame. Apple's
    OpenGL shows nothing when a framebuffer other than the window's is
    bound at the swap, and the renderer's stays bound while HDR Output
    runs. The pass now binds the window's, has SDL swap, and binds the
    renderer's again. A hidden run cannot see this.
  - Colours below white are read as the 8-bit window's are: screen
    captures of the 8-bit window, the float window and the float window
    with HDR Output on (Tone Mapping off, the same moment of Dam's
    opening) averaged 46.7, 46.6 and 46.6 in blue, 38.7, 38.6, 38.6 in
    green and 27.8 in red each. So the pass writes the frame unconverted.
    A screen capture clips at white, so how bright a highlight looks is
    for the owner's eyes.
  - In the game's own window the headroom went from 1.20 to 3.18 in 1.1 s
    and 4.00 in 2.1 s (the brightness the Mac was at; 16.00 at most).
- **Why the float window is not every game's:** with the float buffer in
  every game and HDR Output off, pictures were compared with the 8-bit
  window's in lockstep (six cases, five screenshots each, the float
  window twice as the control). At the capture settings and at the
  player's defaults (Tone Mapping and Baked Lighting on) they matched
  (30 of 30; 27 of 30 against a control of 28 of 30, steps of 1 and 2).
  With anti-aliasing off (`msaa=1`, the benchmark's matched preset) none
  of 30 matched, by up to 3 levels in 255, the control matching 30 of 30:
  there the game draws straight into the window
  (`game_renders_to_framebuffer` is false in `gfx_pc.cpp`). The likely
  cause, not isolated, is that a float buffer keeps what an 8-bit one
  rounds at each blend. The plan's rule for a changed picture was a float
  buffer only for a game launched with HDR Output on. As built, a game
  launched with it off matches the build before the change with
  anti-aliasing off (30 of 30). A game launched with it on keeps its
  float window when HDR Output is switched off in play, so with
  anti-aliasing off its picture can differ by those few levels until the
  next launch.
- **Loading frames** (FORK-090) stay black with HDR Output on: the pass
  does not draw over a frame `gfx_sdl2.cpp` has just blanked. By reading
  alone, not run: the Windows presenter shows the float target whatever
  was blanked, so such frames may be seen there with HDR Output on.
- **Pictures by `GE_SHOT`** are read before the pass at swap, as on
  Windows, so they hold the float frame cut at white.
- **Test switches:** `GE_MAC_FLOAT_WINDOW=1` or `0` asks for the float or
  the 8-bit window whatever is saved; `GE_HDR_FORCE=1` runs HDR Output on a
  screen without headroom, as before.
- **Deprecated ground:** all of this is Apple's OpenGL, deprecated since
  macOS 10.14. The layer behind the view is a plain `CALayer` subclass
  (`_NSOpenGLViewBackingLayer` on macOS 27.2), and `CALayer` has
  `wantsExtendedDynamicRangeContent` only since macOS 14, so on macOS 11
  to 13 HDR Output reads as unavailable (by the SDK's header; not run
  there). The SDK marks that property deprecated since macOS 26 in favour
  of `preferredDynamicRange`; it works on 27.2. If a later macOS drops it
  or the float surface, the game logs which and HDR Output reads as
  unavailable; `preferredDynamicRange` is then the next thing to try.
- **Sources:** `port/fast3d/gfx_sdl2.cpp` (the float window, the six
  presenter functions for macOS, the hand-over between threads),
  `port/fast3d/gfx_hdr.inl` and `gfx_pc.cpp` (the pass and the peak, each
  under `__APPLE__`), `port/fast3d/gfx_hdr_dxgi.cpp` (its stubs step
  aside on a Mac), `port/src/port_macos_edr.c` and
  `port/include/port_macos.h`, `port/include/port_graphics_render.h` (the
  two macros and the `PORT_HDR_RESTART` state), `port/src/port_graphics.c`,
  `port_options.c`, `port_watchpages.c`, `port_option_help.c` and
  `src/game/front.c` (the rows, notes and help).
- **Cost, HDR Output off** (hidden runs, 1920x1080, unpaced,
  `bench.py run --smoke --hidden`, medians of three; "before" is commit
  924e83e5 built into its own tree, since `stock.py` builds only Windows
  programs; `GE_PROFILE` is Windows code, so there is no profile):

  | Scenario | Preset | Before fps | After fps | Before render ms | After render ms |
  |---|---|---:|---:|---:|---:|
  | cradle-fight | default | 417 | 425 | 1.94 | 1.90 |
  | dam-walk | default | 596 | 591 | 1.23 | 1.23 |
  | temple-4p | default | 419 | 425 | 1.92 | 1.90 |
  | cradle-fight | matched | 924 | 888 | 0.73 | 0.72 |
  | dam-walk | matched | 1235 | 1236 | 0.44 | 0.43 |
  | temple-4p | matched | 944 | 957 | 0.65 | 0.65 |

  Each difference in fps is inside the runs' own range (up to 7% for
  cradle-fight matched). A first session, with the executable from before
  three small functions changed place in `gfx_sdl2.cpp`, gave the same:
  422 to 424, 590 to 589 and 425 to 431 at default; 869 to 914, 1,231 to
  1,291 and 976 to 996 matched.
- **Cost, HDR Output on** (the same session kind, one executable, Tone
  Mapping on in both; a temporary preset, not kept):

  | Scenario | HDR off fps | HDR on fps | HDR off render ms | HDR on render ms | HDR off swap ms | HDR on swap ms |
  |---|---:|---:|---:|---:|---:|---:|
  | cradle-fight | 392 | 446 | 2.10 | 1.73 | 0.45 | 0.50 |
  | dam-walk | 537 | 637 | 1.39 | 1.10 | 0.45 | 0.46 |
  | temple-4p | 317 | 327 | 2.66 | 2.46 | 0.49 | 0.59 |

  HDR Output on measured faster, by 3 to 19%, beyond the runs' range, in
  two sessions. The cause was not isolated. It is not the float window:
  the same runs with `GE_MAC_FLOAT_WINDOW=1` and HDR Output off gave 386,
  523 and 313 fps. The draws are the same (240, 127 and 189 a frame). Two
  things differ and either may be it: the grade's HDR branch leaves out
  the filmic curve, and the anti-aliased frame is resolved into a texture
  and copied, not blitted into the window. These are hidden windows, for
  which the screen's headroom stayed 1.20: what the system spends showing
  extended range is not in them, and no visible run was timed.
- **Late loads** (`late_load_audit.py`, hidden, original textures, 26
  stages): the build before, this build, and this build with
  `hdr_output=1` logged the same late events in all 26 by kind and name.
  HDR Output's program and float targets are made on the first frame of a
  game launched with it on.
- **A first-use stall the audit does not name, recorded as the feature's
  price.** The first of three full audits with HDR Output on had one
  frame of 45 to 55 ms in play in eight stages (Dam at tick 1,197, where
  the intro ends), all in the renderer and none in the swap; the two
  later ones and six repeats of Dam and Silo had none. It is macOS's own
  pipeline cache: Apple's OpenGL builds a Metal pipeline the first time a
  program draws into a target of a new format, and keeps it for later
  launches (`com.apple.metal` under the user's cache folder was last
  written during that first audit). The same holds without HDR Output: a
  target never used on this Mac (8x anti-aliasing) gave frames of 12 to
  21 ms on Dam's first run and none on its second, HDR Output off and on
  alike, the cache growing on each first run. So a player meets these
  frames once after first turning HDR Output on, as after first changing
  anti-aliasing, and not again while macOS keeps its cache. The shader
  prewarm compiles programs and draws nothing, so it does not reach
  this; drawing each program into the frame's own format while loading
  would, for every setting and not this one alone, and is not done.
  The owner's first launch with HDR Output on (2026-12-12, visible,
  system fullscreen at 3456x2168, 2x anti-aliasing) had four frames of 41
  to 99 ms in the menus before play, 28 to 79 ms of each in the renderer;
  the launch before it, HDR Output off in a 640x480 window, had one of
  50 ms there. The next launch, HDR Output on at the same size, had none
  over 50 ms in the menus, so the longer ones did not come back; play on
  Dam began with one frame of 41 ms in the first and 32 ms in the next,
  and then held 120 frames a second (worst frame 9.4 ms over 20 s).
- **Switching in play** (the owner's F2 presses, same launch, visible):
  the first switch off took one frame of 83 ms, 52 ms of it in the
  renderer; each of the five switches after it, off or on, took one frame
  of 25 to 26 ms, 18 to 23 ms in the renderer, or none the log names.
  Each switch on read the screen's headroom as 4.00 times white at once,
  the window having kept its extended range since launch.
- **Checks (2026-12-11 and 12, on the owner's Mac, every game window
  hidden unless said):**
  - `test_macos_host.sh` (64-bit) with the new `test_macos_edr.c`: the
    display rule, the peak, the message table with and without AppKit
    loaded, a layer class with and without the switch, a missing window.
    `test_ads.sh`'s Graphics page test gained the next-launch note.
    `macos_harnesses.sh`: 62 passed, 2 skipped by name, 0 failed.
  - `macos_platform.py check`: 15 of 15 cases, the new case (o) among
    them (HDR Output saved on, `GE_HDR_FORCE=1`, `GE_GLSHADOW_CHECK=1`:
    a float back buffer, the extended range asked for, the headroom read,
    no refusal, no remembered GL state unlike the driver's), with seven
    tests of its log reading in `test_macos_platform_strict_cases.py`.
  - The 20 missions (`audit_buffers.py --mission-smoke --video`): 20 pass,
    HDR Output off. With HDR Output and Tone Mapping on, six lockstep
    cases (Dam, Facility, Runway, Statue, Cradle, Temple with four
    players) passed with 0 mismatches of remembered GL state.
  - Pictures with HDR Output off against the build before: 30 of 30
    lockstep screenshots identical with anti-aliasing off, and 30 of 30
    at the capture settings.
  - Comparison builds (`GE_COMPARE`, which keep the 8-bit window and have
    no HDR Output row) of this change and of the commit before:
    `lp64_equiv.py run --video`, five sets, two repeats each, then
    `compare`: simulation 38 of 38 streams identical, pictures 38 of 38,
    sound 24 of 24. The aarch64 Linux run was not made again; the commit
    before is what was last compared with it.
  - The 64-bit gate in the aarch64 container (401 and 446 files compiled,
    0 failed), `narrowing`, `unprototyped` and the pointer-type check
    there; `lp64_casts.py check` and `lp64_overlays.py check --no-defects`
    on the host; the settings placement and reset checks; the standards
    checks.
  - Seen in a visible window (10 s runs of Dam, announced): the picture
    with HDR Output on, and the screen's headroom rising to 4.00.
- **Above white on the screen, measured** (2026-12-12; `screencapture -H`
  of a visible window, decoded to extended linear sRGB with 1.0 as white;
  throwaway programs, not kept):
  - The window reads float values as extended sRGB: 1.25, 1.5 and 1.75
    written showed as 1.66, 2.53 and 3.63 times white, and 3.0 as the
    headroom, 4.00. With neither the layer's switch nor the view's flag
    the same 3.0 showed as 1.00. The switch and the flag showed alike.
  - The grade encodes with a 2.2 power, above white as below it, so a
    highlight shows up to 7% brighter than the grade's figure and the top
    of the shoulder clips at the headroom. Left as it is.
  - How much of the picture goes above white depends on the level. With
    the owner's settings (Brightness 150, Contrast 90, Intensity 50, Glow
    100, Auto Exposure 60) in a 640x480 window, the opening view of Dam
    had 0.025% of the window above white with HDR Output on, the
    brightest at 2.21, and was the same picture otherwise (99th
    percentile 0.51, against 0.50 with it off). Surface's had 2.2% above
    white, its 90th percentile at 0.90 against 0.72 and its 99th at 1.33
    against 0.89.
  - The owner, playing Dam in fullscreen and pressing F2, saw no
    difference between on and off (2026-12-12). That is the grade, which
    is the Windows one: it lifts only what is near white, and Dam's
    opening has almost none. On Surface, looking at the snow, the owner
    saw "a slight difference", and asked for a setting that lifts every
    pixel, with a top end that is drastically brighter, for comparing.
- **HDR Brightness (2026-12-12, at the owner's request; macOS only).**
  A row under HDR Output in both menus, 0 to 100% in steps of 5, default
  75, `hdr_brightness` in `[display]`; it changes as it is moved. Windows
  has HDR Paper White for this and does not get the row.
  - **The comparison profile (2026-12-20).** `lp64_equiv_profile.py`'s
    `ALL_ON` must name every fork setting, and the key was not added to it
    with the row: `test_lp64_equiv_cases.py` runs only in CI's tests job,
    which the branch `macos/strict` never reached, so it failed on the
    first push to `main` with this work and that push published no build.
    The profile now sets `hdr_brightness` to 100. Only the macOS and Apple
    TV presenters read the key, so the Linux comparison builds' pictures
    cannot follow it; no comparison set was rerun.
  - **What it is:** the share of the screen's HDR range the whole picture
    takes; the rest stays as room for highlights. The owner chose a share
    of the range over a fixed multiplier, and the whole frame (HUD, text
    and menus too) over the 3D scene alone, which would have needed Tone
    Mapping on, done nothing in menus and edited the grade Windows
    shares.
  - **Default 75%** (the owner's choice, 2026-12-12): built with 0, the
    picture from before the setting, until the owner had tried it. They
    played Surface in fullscreen at a headroom of 4.00, stepped the
    slider in two stretches of play, stopped at 75% and asked for that
    as the default. At a headroom of 4 it shows the picture 2.83 times
    white and leaves highlights 1.41 times more. So HDR Output, turned
    on, now brightens the whole picture on a Mac, as it does on Windows
    through Paper White; 0% is the highlights-only picture MAC-007
    first had. The log of that run had no error and no frame over 15 ms
    in the stretches where the slider moved (fullscreen 3456x2168, 120
    fps).
  - **The sum:** with headroom `h` and the setting `t` from 0 to 1, the
    frame is shown `h^t` times brighter and the grade's peak is
    `h / h^t`. At 0% that is 1 and `h`; at 100%, `h` and 1 (the grade's
    shoulder then ends at the picture's white); at 50% with a headroom of
    4, the picture is 2 times white and highlights reach 2 times more.
    `portMacEdrPictureScale` and `portMacEdrGradePeak` in
    `port/src/port_macos_edr.c`, which ask AppKit nothing; a share
    outside 0 to 100 is held to its ends, and a screen with no headroom,
    or no number for one, scales nothing.
  - **Where:** `gfx_sdl2.cpp` gives the renderer both figures from the
    headroom it already keeps in an atomic (`gfx_sdl_mac_edr_peak`, which
    `gfx_pc.cpp` already called, and `gfx_sdl_mac_edr_scale`). The pass
    at swap (`gfx_hdr.inl`, the Mac shader) multiplies the frame by the
    scale in linear light, decoding and encoding with the sRGB curve,
    because that is how the window reads what it is given (measured,
    above); at a scale of exactly 1 it copies the frame untouched. The
    scale goes in the `uScale` uniform the Windows pass already had,
    whose location is kept from link time. No GL query, no new program,
    target or texture.
  - **What a player gives up for it:** the brightness keys change the
    game's picture less as the setting rises, and at 100% not at all,
    since the picture is then at the panel's limit whatever the screen's
    white is. White text and the menu folders are as bright as the rest.
    With HDR Output off or not running the setting does nothing.
  - **Input:** an ordinary option row, so keyboard, mouse and gamepad
    change it as they do the other sliders; Home / End reach it and
    Page Up / Page Down step it in play, with "(HDR Output is off)" in
    the message when it is.
  - **On the screen, measured** (visible 640x480 window, Surface's
    opening view, the owner's settings, headroom 4.00, `screencapture
    -H` as above; brightest channel as multiples of the screen's white):

    | HDR Brightness | Median | 90th percentile | 99th | Brightest | Mean luminance | Above white |
    |---|---:|---:|---:|---:|---:|---:|
    | 0% | 0.316 | 0.898 | 1.327 | 1.878 | 0.345 | 2.2% |
    | 50% | 0.630 | 1.791 | 2.526 | 3.232 | 0.687 | 21.1% |
    | 100% | 1.261 | 3.082 | 3.671 | 4.010 | 1.313 | 58.0% |

    The 0% row is the earlier Surface capture to the last digit. The
    median, which the grade's shoulder does not reach, is 1.99 times
    brighter at 50% and 3.99 times at 100%, for 2 and 4 by the sum, and
    nothing passes the headroom. The HUD was not measured apart from the
    picture: the pass scales the frame whole.
  - **Checks (2026-12-12, hidden unless said):** `test_macos_edr.c`'s six
    new cases (written first, and failing until the two functions
    existed) and `test_graphics.c`'s default and clamp, in
    `test_macos_host.sh` and the 62 harnesses of `macos_harnesses.sh`;
    the settings placement and reset checks; `macos_platform.py check`,
    15 of 15, with case (o) now at `hdr_brightness=50`, so the scaled
    copy runs under `GE_GLSHADOW_CHECK=1`; Dam, Surface, Facility,
    Frigate, Statue and Temple for two players in lockstep with HDR
    Output on at 0% and at 50%, each with 0 GL state mismatches; and the
    30 pictures kept from those runs at 0%, identical to the same runs
    of the executable from before the setting.
  - **Cost** (`bench.py run --hidden`, the three smoke scenarios, 1920x1080,
    unpaced, medians of three; "before" is this branch's executable from
    before the setting, run in turn with this one; hidden windows, whose
    screen kept a headroom of 1.20, so 100% scaled by 1.2):

    | Scenario | Settings | Before fps | After fps | Before render ms | After render ms |
    |---|---|---:|---:|---:|---:|
    | dam-walk | default (HDR Output off) | 584 | 568 | 1.26 | 1.28 |
    | cradle-fight | default (HDR Output off) | 396 | 410 | 2.03 | 1.97 |
    | temple-4p | default (HDR Output off) | 435 | 431 | 1.85 | 1.87 |
    | dam-walk | matched | 1234 | 1197 | 0.46 | 0.46 |
    | cradle-fight | matched | 858 | 872 | 0.79 | 0.76 |
    | temple-4p | matched | 966 | 940 | 0.67 | 0.67 |
    | dam-walk | HDR Output on, 0% | 727 | 758 | 0.84 | 0.82 |
    | cradle-fight | HDR Output on, 0% | 483 | 498 | 1.47 | 1.45 |
    | temple-4p | HDR Output on, 0% | 550 | 555 | 1.19 | 1.19 |
    | dam-walk | HDR Output on, 100% | 815 | 821 | 0.81 | 0.80 |
    | cradle-fight | HDR Output on, 100% | 529 | 528 | 1.40 | 1.42 |
    | temple-4p | HDR Output on, 100% | 614 | 615 | 1.17 | 1.17 |

    The executable from before ignores the key, so its two HDR rows are
    the same settings: they differ by up to 12% between the two blocks of
    runs, which is how far this session drifted, and only a row's own
    pair compares. No pair differs by more than 4% in fps or 0.06 ms in
    the renderer, in either direction, against run-to-run ranges of 1 to
    13%; the scaled copy at 100% is within 1% and 0.02 ms of the plain
    one. No cost measured. Visible runs, where the screen's headroom
    rises to 4, were not timed.
  - **Late loads:** `late_load_audit.py --no-pack --stage dam --stage
    surface`, hidden, with `hdr_output=1` at 0% and at 50%: the same
    1,542 and 431 late events by kind and name (`--compare`). The pass
    uses the program HDR Output already compiled.
  - **64-bit gate:** in the aarch64 container, `lp64_diagnostics.py gate`
    (401 and 446 files compiled, 0 failed), `narrowing --check` (0) and
    `unprototyped --check` (3, all allowed); on the host, `lp64_casts.py
    check` (24, all allowed) and `lp64_overlays.py check --no-defects`
    (0 defect lines).
  - **What the kept pictures do not show:** `GE_SHOT` reads the frame
    before the pass at swap, so the scale is never in them, and the
    harness's pictures were the same with Tone Mapping off as on, so the
    grade's peak is not in them either (not traced). They show that the
    scene is drawn as before; the table above is the check of the rest.
- **On `macos/strict`, over the pipeline warm-up (2026-12-12).** The
  work was committed on its own branch and rebased onto `macos/strict`,
  one commit over [FORK-134](FORK-134.md), with no conflict. The combined
  tree was rebuilt and checked, hidden: `test_macos_host.sh`, the 62
  harnesses, `macos_platform.py check` (15 of 15), the 64-bit gate (401
  and 446 files, 0 failed; 0 narrowings; 3 unprototyped calls, 24 casts
  and 1,662 overlay sites, all allowed or reviewed), and
  `late_load_audit.py` on Dam, Surface and Silo with HDR Output off and
  on: the same late events and no long frame either way. FORK-134 draws
  each combiner program once while loading, again when a target's format
  changes, which is the case the first-use stall above describes for the
  float targets; it does not cover the grade or the pass at swap, and
  these audits ran on a warm pipeline cache, so that stall with HDR
  Output on was not measured again.
- **Not done:** a resize, a move to a monitor without headroom; any Mac
  or display but this one; macOS 11 to 26; HDR Brightness on a screen
  whose headroom is not 4. The new row was not photographed in either
  menu: `GE_MENU=zgraphics` opens Enemies, because `portMenuHarnessSheet`
  in `src/game/front.c` tests `zg` for `zguards` first (so since
  FORK-081; left as found). The row's text is in the executable and the
  placement check passes. The review gallery was then stale for the
  strict-tier files (`hand_gallery.py verify` said so), which kept this off
  `main` until the gate was retired on 2026-12-20
  ([FORK-022](FORK-022.md)). The Windows program is untouched by reading
  (every renderer edit is under `__APPLE__`, bar the stubs' `#elif`) and
  was not built here.

**HDR Output on Apple TV (TV-006, 2026-12-12, at the owner's request).** The
owner asked for HDR Output on the other platforms and chose the Apple TV
first. The [Apple TV plan](../scripts/port/apple_tv_plan.md) had HDR as a
non-goal; the owner lifted it for this (its decisions 8 and 9 are theirs,
of the same day). The plan's non-goal "a Metal renderer" stands: nothing
here uses Metal.

- **What a player gets:** Iron Sights > Graphics > HDR Output
  and HDR Brightness, in both menus, on tvOS 26 or later
  (`PORT_HDR_OUTPUT_AVAILABLE` and `PORT_HDR_BRIGHTNESS_AVAILABLE` are 1
  for every Apple build but a comparison one;
  `scripts/port/test_hdr_rows.c`, compiled four ways by
  `test_macos_host.sh`, holds that). `hdr_output` was 0 by default until 2026-12-20 and is 1
  since (**HDR Output on by default** above); `hdr_brightness` is 75. It
  switches in play, with no relaunch. A Siri
  Remote has no F2, so the rows are the way in; a keyboard paired with the
  Apple TV was not tried. The row's help says what to set on the Apple TV
  (`port/src/port_option_help.c`, `tools/midas_ini_help.txt`).
- **Why it is not the Mac's route.** SDL's framebuffer on tvOS is EAGL's,
  which has only 8-bit formats, so no back buffer can carry what is above
  white. With HDR Output on, the renderer uses its float targets as on
  Windows and the Mac (`gl_hdr_sync` now lets OpenGL ES through on tvOS),
  and the pass at the swap draws the frame, with the Mac's shader (HDR
  Brightness' scale in the sRGB curve's linear light; `precision highp`
  for ES), into one of two half-float IOSurfaces, in turn. OpenGL ES takes
  each as a texture's storage (`-[EAGLContext texImageIOSurface:...]`,
  `GL_RGBA16F`), with a framebuffer of its own (`gl_hdr_tv_fbo`). A plain
  `CALayer` over SDL's view, flipped (OpenGL's first row is the picture's
  last) and marked `preferredDynamicRange` high with a `contentsHeadroom`
  of 4, is given the surface just drawn as its `contents`, after a
  `glFlush`, in a transaction of the render thread's own. The surfaces
  are marked extended sRGB, the frame's own encoding.
- **SDL still swaps.** Its framebuffer is cleared to black under the
  layer each frame (`glClearBufferfv`, which leaves the clear colour) and
  swapped, because that swap is what waits for the screen: without the
  clear the game ran 78 to 90 frames a second on the 60 Hz television
  (measured, Surface), which the layer would show unevenly; with it, 60,
  the wait in the swap (about 11.5 ms of a 16.7 ms frame) where the
  8-bit path has it in its drawing.
- **The television's mode (decision 8).** A television stays in an SDR
  mode unless the Apple TV's Format is an HDR one. With HDR Output on,
  the game asks for an HDR10 mode at the screen's rate as a video player
  does (`AVDisplayManager.preferredDisplayCriteria`, a 3840 x 2160 HEVC
  format description with BT.2020 primaries and the PQ curve), and gives
  the mode back when HDR Output is turned off. tvOS grants it when Match
  Dynamic Range is on (Settings > Video and Audio > Match Content), and
  the screen is black for about 2 s at each change. With Match Content
  off and an SDR Format the request is ignored (measured with the probe)
  and what is above white can only clip; tvOS gives the game no way to
  tell (below), so the help line says what to set and the log says which
  way Match Content is.
- **How bright (decision 9).** tvOS does not say how far above white the
  television goes: `UIScreen.currentEDRHeadroom` read 1.2 falling to 1.0
  and `potentialEDRHeadroom` 1.0, in SDR and in the HDR mode alike,
  while the owner saw steps to 6 times white. The headroom is a fixed 4
  (`PORT_TVOS_HDR_HEADROOM`), which HDR Brightness shares as on a Mac: at
  75% the whole picture is 2.83 times white and the grade's highlights
  reach 1.41 times above that. `hdr_display_peak` stays 0, unknown.
- **When it does not run.** tvOS before 26 (no `preferredDynamicRange`):
  "HDR Output (unavailable here)". An Apple TV or television that cannot
  play HDR video (`AVPlayer.eligibleForHDRPlayback`, asked every 120
  frames as the other presenters ask their display): "HDR Output (this
  television has no HDR)". OpenGL ES refusing a surface as a target:
  unavailable, and not tried again that run. A comparison build keeps the
  8-bit path and has no rows. None of the three was met on the owner's
  set-up, so they rest on reading, not on a run.
  Since 2027-01-01 it also waits while a first launch makes its weapon
  icons, which OpenGL ES cannot read back from a float target, and comes
  on after them ([FORK-019](FORK-019.md)).
- **The probe first (2026-12-12).** A throwaway SDL2 and OpenGL ES 3
  program, signed and installed as the check app, never committed, on the
  owner's Apple TV 4K (third generation, tvOS 27.2.1, 3840 x 2160 at
  60 Hz) and Samsung television. It found: `GL_EXT_color_buffer_half_float`
  present; a half-float IOSurface bound with `texImageIOSurface` is a
  complete framebuffer, with no GL error; a plain layer given the surface
  and a float `CAMetalLayer` fed by a blit both show it, so Metal is not
  needed; `CAMetalLayer`'s own extended-range switch is not on tvOS; with
  Match Dynamic Range on and the mode asked for, **the owner saw the
  strips brighter than white in both routes, "all seven or nearly" of the
  seven steps from 1.5 to 6 times white**; with it off, nothing changed
  mode. Under a load that left the GPU about a frame behind, 15
  screenshots over the two routes showed no frame before it was finished
  (a test pattern cleared red first), with `glFlush` alone. The first
  design, a Metal layer fed by a copy, was dropped for the plain layer.
- **In the game, on the Apple TV** (the check app, 45 to 60 s on Surface,
  Tone Mapping on, `GE_GLSHADOW_CHECK=1`):
  - HDR Output on: the log has "this Apple TV and its television can
    show HDR; highlights are taken to reach 4.00 times white" and "ge:
    tvos: HDR Output on: the television is asked for an HDR mode; Match
    Content is on"; 60 frames a second; 0 state mismatches in 418,078
    queries, 18 asked of the driver in all, none more in play; the
    device's screenshot, which is SDR, shows the picture whole and
    upright through the layer, its snow clipped as a 2.83 times picture
    must be there.
  - HDR Output off, the same build: 60 frames a second, the 8-bit path.
    Late loads and long frames are alike both ways (2 and 3 late loads,
    the same hand model and 8 x 7 upload; the level's first frame 435
    and 437 ms).
  - Switched in play by `GE_HDR_FLIP=600` (new, an audit switch beside
    `GE_HDR_FORCE`: HDR Output is held off for every second 600 frames),
    three times each way: the layer goes and comes, the television is
    given its mode back and asked again, 60 frames a second in both
    states, 0 mismatches, and the 8-bit picture afterwards is the
    ordinary one. Each switch has one frame of 350 to 390 ms (off: in
    the drawing, the targets and their pipelines being remade for the
    other format; on: 290 to 330 ms of it in the swap) and a second of
    about 80 ms after a switch off. They fall inside the television's
    2 s of black.
- **Memory:** the two surfaces are 3840 x 2160 at 8 bytes a pixel, 66 MB
  each, beside the float targets HDR Output has everywhere. They are
  freed when HDR Output is turned off.
- **A fault in MAC-007's commit, fixed here.** `gfx_hdr.inl` tested
  `TARGET_OS_TV` without including `<TargetConditionals.h>`, which
  `test_tvos_guards.py` fails (it did at `6e516dfe`, where the Mac's 62
  harnesses, which do not run that test, passed). It compiled as meant,
  because `gfx_opengl.cpp` includes the header before this file. The
  file now includes it itself.
- **Sources:** `port/src/port_tvos_hdr.m` and
  `port/include/port_tvos_hdr.h` (new: the surfaces, the layer, the mode;
  Objective-C, not strict tier), `port/src/port_edr_math.c` (new: HDR
  Brightness' three sums, moved word for word out of
  `port_macos_edr.c` so that tvOS compiles them without AppKit's calls),
  `port/fast3d/gfx_hdr.inl`, `gfx_sdl2.cpp`, `gfx_pc.cpp` and
  `gfx_hdr_dxgi.cpp` (strict tier; every edit under `TARGET_OS_TV` or
  `__APPLE__`, bar `GE_HDR_FLIP` and the stubs' `#elif`),
  `port/include/port_graphics_render.h`, `port/src/port_graphics.c` and
  `port_option_help.c`, `CMakeLists.txt` (the two files, and IOSurface,
  AVKit and CoreMedia for tvOS), `scripts/port/tvos_build.py` and
  `tvos_device_bench.py` (`device-bench` and `device-smoke` take `--ini
  K=V`, a `[display]` line for the run's midas.ini; 3 new cases in
  `test_tvos_device_bench.py`, 10 in all).
- **The simulator has none.** Its SDK declares no `texImageIOSurface`
  (the device's does), so `port_tvos_hdr.m` compiles the call out under
  `TARGET_OS_SIMULATOR` and says the system cannot: with `hdr_output=1`
  saved, the simulator app played its 900 frames on the 8-bit path with
  no error. CI builds the simulator trees, which is how this was found:
  the first build of one here failed on that call.
- **Checks on the Mac (2026-12-12, hidden):** the tvOS video trees for
  the device and the simulator and a headless simulator tree build;
  `test_tvos_guards.py`, `test_tvos_menu_rows.py`, `test_tvos_cmake.py`,
  `test_tvos_build.py` and `test_tvos_device_bench.py` pass;
  `test_macos_host.sh` (with the moved sums and the four row cases) and
  the 62 Mac harnesses pass; the Mac game rebuilt and
  `macos_platform.py check` is 15 of 15; settings placement and reset,
  `perf_markers.py` and the standards check pass; the 64-bit gate in the
  aarch64 container (401 and 446 files, 0 failed; 0 narrowings; 3
  unprototyped calls, 24 casts and 1,662 overlay sites, all allowed or
  reviewed). The Mac's smoke benchmark, the commit before against this
  tree (`bench.py run --smoke --hidden`, three runs each): average
  frames a second differ by -2% to +2% over the six cases, inside the
  runs' own 1 to 6%; the Mac's and Windows' only new per-frame work is
  `GE_HDR_FLIP`'s test of a cached number, so no profile was taken.
- **The 20 missions on the Apple TV with HDR Output on (2026-12-12):**
  `device-smoke --ini tone_mapping=1 --ini hdr_output=1`, 20 of 20 pass
  in 1,705 s.
- **Frame time on the Apple TV, and HDR Output's price there
  (2026-12-12).** `device-bench` at 1080 lines (tvOS's default) and at
  4K, Tone Mapping on, 3,600 frames a run, median ms a frame. The first
  set ran one after another, each scenario three times (4K once): the
  commit before, this tree with HDR Output off, then on.

  | Scenario | 1080 before | 1080 off | 1080 on | 4K off | 4K on |
  |---|---:|---:|---:|---:|---:|
  | `cradle-fight` | 16.76 | 16.81 | 17.04 | 66.87 | 73.51 |
  | `dam-walk` | 16.71 | 16.73 | 23.18 | 66.82 | 77.06 |
  | `temple-4p` | 20.72 | 22.57 | 37.59 | 113.53 | 133.98 |

  That set alone misleads: the Apple TV slows under benchmarks run one
  after another, whatever is being measured, and HDR Output ran last.
  Four more sets of `temple-4p` at 1080 (one run a case) show both
  effects:
  - **The Apple TV slows by about 40% when runs follow each other, and
    two minutes idle restore it.** With HDR Output off and never on in
    the set: the commit before 21.9 ms, this tree 26.9, the commit
    before 29.1, this tree 30.2, in that order with a minute between.
    Alternated with HDR-on runs, HDR Output off went 22.5, 31.4, 31.5,
    31.8. After two idle minutes it took 22.5 and 21.8 again. Heat is
    the likely cause (the box has no fan), but the system's thermal
    state read "serious" through seven such runs and never changed, so
    that is not shown.
  - **HDR Output costs about 9 ms a frame in this scene, warm or
    rested.** Alternated without a pause: off 31.4, 31.5, 31.8; on 39.8,
    40.1, 40.5. Each after two idle minutes: off 22.5 and 21.8; on 30.8.
  - **HDR Output off is unchanged from the commit before.** The two
    alternated, each run after two and a half idle minutes: the commit
    before 22.1, 21.3 and 21.0 ms; this tree 21.4, 21.2 and 21.0 (99th
    percentile 25.7 to 27.6 and 25.5 to 26.4). Rested runs repeat within
    about 1 ms, which the runs one after another never did.
  - **Where it goes (2026-12-19, the tree reconfigured for Xcode's tvOS
    27.3 SDK).** `temple-4p` at 1080, one run a case, each after two and
    a half idle minutes, mean ms a frame; the steps were left out by
    switches in the tree only for these runs. HDR Output off 19.8 and
    20.5 (first and last of eleven); on 27.6 and 28.2, so about 8 ms.
    On, without the last pass's draw: 22.9. Without the layer's update:
    24.9. Without SDL's clear and swap: 26.2 (and 26.2 again in a second
    set). The three savings (5.0, 3.0, 1.7) come to more than the 8, so
    they overlap: a surface that is never drawn is likely cheaper for
    tvOS to show as well. Read together, the last pass, tvOS's showing
    of a 4K float layer and the second swap cost 2 to 3 ms each.
  - **The last pass's sums are not the cost.** A plain copy in its place:
    27.0 ms. The same sum with one `pow` (above the sRGB curve's toe,
    scaling in linear light is a line): 27.8. With none: 27.5. So the
    pass costs what moving a 4K half-float picture once more costs.
  - **The television's HDR mode costs nothing.** HDR Output off with the
    television asked for its HDR mode, rested: 20.5 ms, the same as off.
    (The fetched log does not carry the line that says the television was
    asked; the code is the one whose line was seen on 2026-12-12.)
  - **Telling the driver the old frames are not needed did nothing.**
    `glInvalidateFramebuffer` on the surface before the last pass, on
    the window target after it, and on both: 28.1, 28.3, 28.3 and 28.3
    against 28.1 for the tree as it is, in one set of seven.
  - **The price as it stands:** with HDR Output on, a level that had room
    to spare still holds 60 frames a second (Surface; `cradle-fight`
    17.0 ms), `dam-walk` fell from 60 to about 43 in the long set (warm;
    not measured rested), and four players on Temple from 50 frames a
    second to 36 (2026-12-19) or from 44 to 32 (2026-12-12), rested. HDR
    Output was off by default then and is on since 2026-12-20. At 4K the
    game is far under 60 either way.
  - **What could lessen it, none tried:** pacing the frames by the
    screen's own tick in place of SDL's second swap (about 2 ms);
    surfaces of 1080 or 1440 lines while Low Res is on, which softens the
    HUD and menus that are drawn at 4K today; a 10-bit surface in the
    television's own encoding (PQ, BT.2020), which tvOS might show
    without a conversion of its own, if OpenGL ES will draw into one;
    HDR Brightness as a blend over the window target, which would spare
    the pass but can only scale the encoded values, so it changes the
    picture's contrast. No profile was taken: the device has no GPU pass
    timer (Apple's OpenGL ES has no timer queries), and the game's own
    sections cannot see tvOS's drawing.
  - **For the next device benchmark:** leave two idle minutes before
    each run, and alternate the builds being compared. Runs one after
    another measure the order they ran in.
- **The owner's look (2026-12-20):** the owner turned HDR Output on in
  the game installed on their Apple TV 4K (the build of 2026-12-12, the
  same HDR code) and said it looks good. They chose to leave the frame
  cost as it is for now.

**`main` merged into `macos/strict` (2026-12-20, at the owner's request).**
The owner asked for `main`'s performance commits (the rendering audit's
later rounds, [FORK-130](FORK-130.md)) and for these checks again. `main`
at `5604d1b9`, 21 commits, was merged over the Apple TV commit `76806b50`;
"before" below is `76806b50` and "after" the merge.
- **What the merge had to settle.** `main` had made HDR Output start on in
  Windows and had written that the Mac and the Apple TV have none (see
  **HDR Output on by default** above, corrected there); their default stayed
  0 in the merge and became 1 the same day, at the owner's word. The README's
  Graphics line, `tools/midas_ini_help.txt` and
  [FORK-123](FORK-123.md) took both sides' text. `main`'s ROM setup window
  and this branch's pipeline warm-up had both taken FORK-131: the warm-up,
  not yet on `main`, is now [FORK-134](FORK-134.md), in its file, the
  comments that name it and its What's New line.
- **Checks on the merged tree:** the Mac video tree (configured fresh for
  the Xcode 27.3 SDK) and the tvOS device tree build; `test_macos_host.sh`,
  the four tvOS tests and the settings, marker, inventory and What's New
  checks pass; `macos_harnesses.sh` 63 passed, 2 skipped by name;
  `macos_platform.py check` 15 of 15; the 64-bit gate in the aarch64
  container 401 and 452 files, 0 failed, 0 narrowings, 3 unprototyped
  calls allowed, 121 pointer-only types as pinned; `lp64_casts.py check`
  24 allowed; `lp64_overlays.py check --no-defects` passes. The three
  smoke scenarios with `GE_GLSHADOW_CHECK=1`, HDR Output off and on: 0
  mismatches in all six runs.
- **Frame rate on the Mac** (`bench.py run --smoke --hidden`, M4 Max,
  1920x1080, unpaced, medians of three, hidden windows with a headroom of
  1.20; "HDR Output on" is a temporary preset, the default one with
  `hdr_output=1` and `hdr_brightness=75`; the Apple TV's runs below were
  going on through `devicectl` at the time):

  | Scenario | Settings | Before fps | After fps | Before render ms | After render ms |
  |---|---|---:|---:|---:|---:|
  | cradle-fight | default (HDR Output off) | 531 | 535 | 1.47 | 1.46 |
  | dam-walk | default (HDR Output off) | 583 | 585 | 1.29 | 1.31 |
  | temple-4p | default (HDR Output off) | 408 | 421 | 2.03 | 1.94 |
  | cradle-fight | matched | 948 | 965 | 0.71 | 0.70 |
  | dam-walk | matched | 1318 | 1351 | 0.43 | 0.42 |
  | temple-4p | matched | 1033 | 1133 | 0.64 | 0.56 |
  | cradle-fight | HDR Output on | 629 | 591 | 1.19 | 1.23 |
  | dam-walk | HDR Output on | 685 | 711 | 1.04 | 1.01 |
  | temple-4p | HDR Output on | 427 | 429 | 1.90 | 1.85 |

  The runs' own range was 0 to 11%. Four players on Temple gained beyond
  it: 10% under the matched settings (render 13% less) and 3% under the
  default ones, which is the audit's outlined-text work. `cradle-fight`
  with HDR Output on read 6% slower in this set and did not repeat: five
  runs each gave 616 and 623 fps (and 528 and 540 with it off). Nothing
  else moved beyond the range. HDR Output on stays the faster setting
  here, as measured on 2026-12-11.
- **Late loads on the Mac** (`late_load_audit.py`, hidden, Dam, Surface
  and Silo, each build with `hdr_output=0` and `=1`): `--compare` finds
  the same late events by kind and name before and after, and with HDR
  Output off and on (1,542, 431 and 742 events), and no long frame in any
  of the twelve runs.
- **Frame time on the Apple TV** (the owner's Apple TV 4K, tvOS 27.2.1,
  `low_res=1080`, `tone_mapping=1`, one run a case in the order shown,
  each after an install of its check app and 150 idle seconds, the two
  builds in turn; ms a frame, median / mean / 99th percentile):

  | Scenario | HDR Output | Before | After |
  |---|---|---:|---:|
  | temple-4p, first round | off | 18.95 / 19.00 / 23.34 | 19.28 / 19.39 / 23.62 |
  | temple-4p, first round | on | 27.06 / 27.04 / 31.18 | 27.44 / 27.37 / 31.74 |
  | temple-4p, second round | off | 19.97 / 19.99 / 24.26 | 19.86 / 19.95 / 24.37 |
  | temple-4p, second round | on | 27.95 / 27.93 / 32.58 | 27.81 / 27.76 / 32.34 |
  | dam-walk | off | 16.70 / 17.00 / 19.54 | 16.69 / 17.01 / 19.52 |
  | dam-walk | on | 17.01 / 19.79 / 33.63 | 17.02 / 19.70 / 33.58 |

  The merge changes nothing here beyond the runs' spread: the two builds
  are within 0.4 ms of each other in every pair, and the second round ran
  up to 1 ms slower than the first in both. `main`'s speed-ups are in
  processor time, and these scenes wait on the Apple TV's graphics at
  1080 lines. HDR Output's price is as before: about 8 ms a frame with
  four players on Temple (19.0 to 20.0 off, 27.0 to 27.9 on). This is
  also the first rested figure for `dam-walk` with it on: the median
  frame stays at 17.0 ms, but the mean is 19.7 to 19.8 ms and the 99th
  percentile 33.6, so some frames take two refreshes; about 51 frames a
  second against 59 with it off.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 9) `port_baked_trace.c`
calls SDL3 (`SDL_AtomicInt`, `SDL_GetNumLogicalCPUCores`, `<SDL3/SDL.h>`; the
CI shim is `scripts/port/sdl_shim/SDL3/SDL.h`). It sorts with the C library's
`qsort` where it called `SDL_qsort`: SDL2's was the C library's on Windows and
SDL3's is SDL's own code, which could order equal centroids otherwise and so
change the picture. Facility's trace gave the same line from `main`'s game and
the branch's: 25,493 vertices, 13,616 triangles, mean ratio 0.853, 395 below
40%. The text above describes the game before it.

**Since upstream 1.1.0 (FORK-148, UPS-005 Task 1, 2026-12-30):**
upstream 1.1.0 has an `hdr_paper_white` of its own, for its SDL_GPU renderer.
Its reading of `midas.ini` came first, so from UPS-002 until this change the
row changed HDR Paper White while the game ran, but a saved value was not
read at the next start: a hidden run with 300 saved answered 200. That
reading is now under `GE_GPU`, which the fork builds off, and the same run
answers 300. Not seen on an HDR display.

**Off with Player Windows (2027-01-01, FORK-150):** upstream 1.1.0's Player
Windows draws and swaps each player's window through GL's framebuffer 0,
which HDR Output replaces, and its presenter has one window. With both on,
every window was black (seen in hidden runs with `GE_HDR_FORCE=1`).
`gl_hdr_sync` now holds HDR Output off while two or more player windows
exist, and it returns when they close. Player Windows' help says so. The same
run draws the main window's picture after the change. Not seen on an HDR
display, nor on a Mac.
