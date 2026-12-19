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

Inherited behaviour: the renderer replays the N64 display lists through
OpenGL into an 8-bit target and presents with `SDL_GL_SwapWindow`. Room
lighting is the vertex colours in the level files; characters, props and guns
use the N64's directional lights. There was no grading, no HDR path and no
light baking.

**Defaults (2026-11-15, the owner's choice):**
- **On by default:** the Windows, Linux and browser builds start with Tone
  Mapping and Baked Lighting on and the Vibrant Look (its values are the
  slider defaults and the fresh midas.ini's), Gun and Hands on. HDR Output
  started off, and has started on in the Windows builds since 2026-12-19.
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
- **macOS, Apple TV, Linux and the browser have no HDR output,** and the
  default stays 0 there, where the key would only ever read "unavailable
  here". Their plans leave HDR out (`macos_plan.md`, `apple_tv_plan.md`);
  it would need a presenter of its own for Apple's extended range, which
  is separate work. A build that gains one turns the default on in the
  same macro.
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

**Gameplay > Iron Sights > Graphics**, a new subsection in both the Options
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
  2026-12-19 and 0 before; 0 in every other build; **HDR Peak Brightness**
  `hdr_peak`, 400-2000 nits, default 1000; **HDR Paper White**
  `hdr_paper_white`, 80-480 nits, default 200), Windows only (the rows and
  keys are compiled out elsewhere and on the Xbox).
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
  [SDL shim](../scripts/port/sdl_shim/SDL.h) (CI; headless builds also compile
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
