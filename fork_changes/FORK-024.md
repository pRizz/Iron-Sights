# FORK-024 — Browser target plan and portability groundwork

**Status:** Desktop browser preview is live on GitHub Pages. The accepted core,
launcher, persistence, deployment/update and measured compatibility gates pass.
Safari remains experimental by the user's explicit decision.

The shared native frame-data capacity/guard fix in FORK-017 also compiles in
the browser target. Optimized Wasm compilation passed; no browser flicker fix
or new browser gameplay acceptance is claimed by the native Aztec investigation.

The browser renderer restores WebGL transparent-border shader uniforms from
each draw's cached texture sampler state, including when no GL texture parameter
change is needed. Previously a HUD glyph could leave `uWebBorder0` at
`[1,1,0]` for a following sky or water draw whose sampler was already cached,
making a single frame sample transparent black. The web-only hook in
`port/fast3d/gfx_pc.cpp` flushes queued triangles before the uniform changes;
`port/fast3d/gfx_opengl.cpp` and `port/web/sampler.*` own the sampler flag and
uniform synchronization. Since FORK-130's fifth round (2026-12-19) each
program remembers the flags it was last sent and an equal value is not sent
again (`web_border_pushed`; `GE_WEB_BORDER=0` sends every time as before,
`GE_WEB_BORDER=check` reads the program's value back where a send is
skipped). The fault above was a flag another draw had set in the same
program, which the remembered value records, so such a draw still sends.
Since 2026-12-19 tvOS, whose OpenGL ES 3.0 has no
border clamp either, compiles the same border and this hook under
`GE_SHADER_BORDER` (`port/web/sampler.h`), and `cmake/shader_border.cmake`
writes the shader's header for both builds (FORK-123, "Stray pixels beside
text"). tvOS gives the border to its grown-glyph programs only
(`GE_BORDER_PROGRAMS`), after it cost the Apple TV up to 7 % of a frame in
every program; the browser gives it to every program still, and what that
costs a browser frame has not been measured. No user setting or default changes. In a matched
headed Chrome Dam cutscene, two one-frame reservoir drops in the baseline
became zero with the fix while the location caption remained visible. A
scripted early-gameplay firing capture removed the three large one-frame sky
patch anomalies seen in its baseline. The reported gate/mountain-wall symptom
was not separately isolated; broader browser and GPU acceptance remains open.
The clean production build reached gameplay without a page error. The render
gallery's two independent passes verified 72 views and 35 icons with zero
changed image cells; only its source fingerprint and HTML changed. Browser
unit tests, typecheck, site artifact verification, gallery integrity/workflow
checks and Bright Builds checks passed. Private ROM-derived captures stay
ignored in `build/web-flicker/`. See WEB-002 in
`scripts/port/web_target_progress.md` for evidence and the next action.

The shared immediate OpenGL renderer now synchronizes `frame_count` and
`noise_scale` with each program before a draw when either value changed since
that program's last upload. Previously these noise/dither uniforms updated on
shader load or restore, so a program that stayed bound across frames could
reuse an old frame count. The retained draw path already synchronized them per
draw. A headed Chrome probe temporarily kept these uniforms active in shaders
without changing the game source: eight opening/menu samples had a stale frame
count before this change, and none of 3,110 sampled draws did afterward. The
ordinary Dam shaders sampled in that audit did not use noise, so this is a
separate conditional state bug, not an identified cause of the Dam texture
flicker. The optimized Wasm/site build, 181 browser tests, typecheck and ten
WebGL sampler cases passed. The native build and two-pass gallery verified 72
views and 35 icons with zero changed image cells; only the gallery's source
fingerprint and HTML changed. No user setting or default changes.

Unlocked browser menus now follow absolute SDL pointer coordinates. Native
menu/controller snaps remain virtual until actual mouse motion or a fresh
button press takes ownership, including the first motion after focus recovery.
This replaces the browser's inherited ignored-warp fallback, which integrated
physical deltas around a virtual snap and retained an offset until the pointer
was swept to window edges. An actual-ROM baseline reproduced offsets of up to
88 native menu pixels. The frontend's small `GE_WEB` hook avoids swallowing
the first absolute handoff; native desktop warp/Wayland fallback and captured
gameplay deltas retain their existing behavior. An ungranted legacy capture
request cannot force a free browser menu back into relative tracking, including
with a saved `smart_mouse_lock=0` preference. No preferences are rewritten.
The browser game stage cancels the browser context menu on right-click, leaving
the native menu's back action available. This applies only inside the game;
the surrounding page retains its normal context menu.
The actual-ROM menu-pointer audit right-clicks from the mode menu back to Files,
then reopens the mode menu; its Chromium run passes all 34 cursor samples.

The focused policy is [menu_pointer.h](../port/web/menu_pointer.h), connected in
`port/src/input_pc.c` and `src/game/front.c`. The ROM-free
[C regression](../scripts/port/test_web_menu_pointer.c) covers repeated snaps,
stationary clicks, ownership, focus reset, first-motion delivery and reentry;
its [runner](../scripts/port/test_web_menu_pointer.sh) runs in Pages CI. The private
[actual-ROM audit](../web/tools/menu-pointer-audit.mjs) requires a matching local
Wasm digest/linker map and observes native state without writing it. It drives
Files, mode, mission, difficulty and briefing screens, rightmost mission
selection, native back/forward navigation, resize, canvas reentry, F2 and
fullscreen with direct coordinates. Prior compensating edge sweeps/offset loops
are removed from the Files, Exit and crosshair-slider audits. Private evidence
stays under `build/web-menu-pointer` and `build/menu-pointer-*`. Earlier debug lock
settings and optimized Edge/Chrome (including double pixel density) passed all
32 baseline menu samples. Captured mouse conservation/Watch recapture, direct slider
dragging/backup/reload, native Files transfer and Exit Game/room resume pass.
Native Start/HUD/ADS/
upstream checks, 155 web unit tests, TypeScript, site allowlist/digest and standards
checks pass. The Windows rebuild and independent gallery passes reproduce all
107 images unchanged; freshness/integrity and eight workflow tests pass.
Publication is tracked in WEB-006.

The launcher has its own Iron Sights icons, which replaced the inherited Project
Midas satellite-dish icon (`port/win/ProjectMidas.ico`) on 2026-11-08. FORK-059
later the same day replaced the desktop icons too. `web/index.html` links
`web/icons/favicon.ico` (16/32/48 px, a rounded tile for browser tabs) and
`web/icons/apple-touch-icon.png` (an opaque 180 px square), and names the Home
Screen entry "Iron Sights" with `apple-mobile-web-app-title`. iOS ignores ICO
favicons for Home Screen icons. Without a touch-icon link, it tried
`/apple-touch-icon.png` at the domain root, outside the `/Iron-Sights/` Pages
path, and then drew a letter tile from the title, so the owner's iPhone showed
a plain "I". Both icons show FORK-046's three-dot sight picture without text,
framed close so the dots stay legible at 16 px.
`scripts/port/make_brand_art.py --icons-only` regenerates them, deterministically.
The PNG and ICO outputs are committed, so the web build needs no Pillow. Vite
emits them under hashed, deployment-relative asset paths. `frontend-files.ts`
allows only these two non-code sources (`ICON_SOURCES`), each under its own
output name. `verify-site.ts` checks both HTML links and that the emitted bytes
equal the committed files. The launcher browser audit fetches both icons beneath
the Pages project path and checks their MIME types and bytes. On 2026-11-08,
the following passed: 19 manifest tests among 228 web tests, TypeScript,
production assembly, the exact artifact policy, and the launcher audit in
system Chrome under `/Iron-Sights/`. `test_steam_art.py` checks the ICO sizes,
the opaque 180 px PNG, and both links. The new icons have not yet been tried on
a real iPhone Home Screen.

Search and link-preview metadata (2026-11-08): the title is now "Iron Sights ·
Play GoldenEye 007 in your browser" (previously "Iron Sights · Browser preview"),
and the description says what the site does and that players bring their own
ROM. Static Open Graph and Twitter tags give the title, description, a
`summary_large_image` card and the preview image's size and alt text. Chat apps
and social sites read these without running JavaScript. The page had
previously offered only its title. The absolute-URL tags (canonical, `og:url`,
`og:image`, `twitter:image`) need the deployed address. `vite.config.ts` injects
them only when `MIDAS_SITE_URL` is set, so a local or forked build never points
at this deployment. The Pages workflow sets it from the repository owner and
name. `web/tools/site-meta.ts` validates the address (https, ending in /, no
query) and builds the tags. A `<noscript>` block gives crawlers and readers
without JavaScript a description, links to the releases and source, and a
statement that the fan project is not affiliated with Nintendo, Rare, Microsoft
or the James Bond franchise owners. `web/public/manifest.webmanifest` names the
app and its 192/512 px and maskable icons for Android and Chrome home screens.
Since 2026-11-08 it uses `display: standalone`, at the owner's request, after
starting with `browser`. This mainly affects Android and desktop Chrome and
Edge, which offer to install the launcher as an app only when the manifest asks
for an app window. It also affects iOS 18 and earlier, where a Home Screen icon
opened in Safari unless the site asked otherwise. Since iOS 26, Safari's Add to
Home Screen sheet turns "Open as Web App" on by default for every site, with or
without a manifest. The owner's Home Screen copy already opened full screen
before this change, so on iOS 26 the manifest supplies only the name and icons.
The player can still turn that switch off for a plain Safari bookmark.

A Home Screen web app on iOS keeps storage separate from Safari. This comes from
iOS 26's default, not from this setting. The remembered ROM, campaign saves,
profiles and settings therefore do not carry over between the two: players pick
the ROM again and can move saves with Export Save and Import Save. Removing the
Home Screen app can remove its storage. No first-run notice explains this.
Standalone behaviour has not been tried on an Android device or older iOS.

The 1200x630 preview image shows the gold title beside the sight picture,
over two lines reading "PLAY GOLDENEYE / IN YOUR BROWSER" (the owner's
wording; previously "PLAY IN YOUR BROWSER" on one line). The two lines share one
size, so the text stays legible when previews are shown at half size. The
preview image and the manifest icons are `make_brand_art.py`
outputs (FORK-059), published unhashed from `web/public` so the absolute
`og:image` URL stays stable. `verify-site.ts` allows the manifest and exactly
the `web/public` images recorded in `scripts/port/brand-art.sha256`
(`brand-assets.ts`), and checks their bytes against that record. A recorded
path may contain spaces, as the tvOS asset catalog's folders do (FORK-123); a
published `web/public` path may not. Until 2026-12-09 the reader refused any
line with a space, so from TV-002 Task 7 (which added those folders) every
`main` push's browser build failed at `brand-assets.test.ts` and Pages was
not deployed. It also checks
the manifest link, that every manifest icon is published, and every absolute tag
when `MIDAS_SITE_URL` is set. The launcher audit loads the manifest, its icons
and the preview image under `/Iron-Sights/`, and asserts the `standalone`
display mode. The audit server maps `.webmanifest` to `application/manifest+json`.

Robots and sitemap files are not added: crawlers read `robots.txt` only at the
`prizz.github.io` root, another repository, and one page needs no sitemap. The
owner can add the site to Google Search Console. A Lighthouse 12.6.1 baseline
of the deployed site before this change scored 100 for accessibility, best
practices and SEO. On mobile it measured a 1.4 s first contentful paint, a
4.7 s speed index, no layout shift, and 6.4 s of JavaScript boot-up (desktop:
0.4 s, 1.8 s and 1.8 s). It gives no performance score, because the page's
largest paint is the WebGL canvas, which Lighthouse never counts as Largest
Contentful Paint. The only non-passing audit, missing source maps, carries no
weight. The local build with these changes keeps all three scores at 100. The
14 new unit tests among 242 web tests, TypeScript, assembly with the Pages
address, `verify:site` (and its rejection of a mismatched address or an
altered image), the launcher audit in system Chrome and `test_steam_art.py`
pass. Real link previews and Android's manifest handling can be checked only
after deployment.

The root CMake project now has Emscripten core and SDL2/WebGL 2 configurations.
It keeps native flags/link processing separate, uses the verified high data
base as the initial correctness layout, and excludes native suspend snapshots
from browser builds. Wasm section syntax, explicit C declarations and local
alias spellings address the first survey failures. Browser arena allocation
uses linear-memory allocation and scheduler waits yield through Asyncify.
Since FORK-130's fourth round (2026-12-19) the link instruments for a
pause only the functions that reach one by direct calls
(`-sASYNCIFY_IGNORE_INDIRECT=1`; `-DGE_WEB_ASYNCIFY_INDIRECT=ON` or
`web_build.py --asyncify-indirect` for the instrumentation before), and
`scripts/port/web_asyncify.py` fails a build in which a function called
through a pointer can reach a pause without a reviewed reason. The same
round turned Emscripten's assertions off in the shipped runtime (owner
decision, 2026-12-19; `-sASSERTIONS=0` with the `asyncify-asserts` check
kept): `-DGE_WEB_ASSERTIONS=ON` or `web_build.py --assertions` links with
them, to reproduce an abort that the shipped runtime reports only as a
trap.
The optimized core reaches Dam and its explicit frame limit. A temporary local
browser harness renders Dam, measures keyboard/mouse control and sound, and
recovers focus without stuck movement. It is not the persistent launcher.

The playable prototype adds transparent-border GLSL
sampling because WebGL lacks native border-clamp sampling. Border flags reach
both ordinary and retained shader programs, nearest/linear sampling includes
correct edge coverage, supported mirror-clamp is enabled explicitly and mipmaps
are generated only after texture upload. Ten synthetic GPU sampling cases pass;
the corresponding real-ROM run emitted no sampler/mipmap warnings. Keyboard
walking exposed a collision callback accepting integers in place of three
floats; its contract is corrected and exercised with synthetic geometry under
native GCC and Wasm. Typed adapters preserve the model-joint enum boundary,
threshold context and debug-thread entrypoint. The optional strict callback
audit passed all 271 video translation units with function-pointer warnings
enabled/fatal. Browser focus recovery resets SDL keys/buttons, relative motion,
port pad caches and queued audio. The page follows menu pointer ownership,
distinguishes intentional menu releases from unexpected lock loss, and resets
input before requesting capture. Browser initial settings additionally bind P
to the watch; Enter/Return now acts as the full Start button on web, including
opening and closing the watch. The former browser-only exception in the shared
Return-only suppression hook now applies on desktop too: Enter's existing Start
binding opens/closes the watch on every platform. Explicit custom Start bindings
still win; no fixed shortcut or saved-binding rewrite is introduced. The native
regression and FORK-029 record this extension. The browser capture handler
leaves Enter to native Start processing,
matching P, while Alt+Enter remains the fullscreen shortcut.
`web/src/browser-settings.ts` owns the browser bootstrap INI and supplies
`look_updown=1` (Upright), including migration of partial configs missing the
key. Explicit saved Reverse/Upright choices remain intact. Upstream 1.0.2b
already initializes its player-option array to Upright; our partial precreated
INI omitted the option's override-mask bit, allowing the original N64 Reverse
default through. This corrects browser bootstrap rather than changing upstream
options code. Tests cover missing keys, explicit choices, CRLF and idempotence;
the private startup audit checks the native-written settings on first and cached
launches. Touch inversion follows the same option as recorded in FORK-028.
`launcher-ui-audit.mjs` checks byte-preserving restore, then the exact missing-key
migration at engine initialization and stable migrated files after reload/ROM
removal. This replaces its pre-migration expectation that a partial INI remain
byte-identical across initialization; the first Pages run caught that stale
expectation and withheld deployment.
Enter activation of the HTML Resume button is kept out of SDL's global key
handler, preserving button activation without an extra in-game Start press.
The Enter extension passes 138 unit tests, TypeScript, native ADS regression,
optimized Wasm/native Windows builds and Chrome/Edge actual-ROM Start/Watch/
Resume/fullscreen checks. Independent gallery refresh changes zero image cells.
CSS aspect ratio avoids SDL's 1x1 sizing probe producing a square canvas.
Only a page gesture requests capture through a C entrypoint that updates SDL's
mouse focus/relative-mode bookkeeping. Automatic SDL deferred capture requests
are disabled on web: a pending automatic request could collide with Resume.
The page waits for confirmed capture and handles intentional menu releases.
Browser capture now explicitly requests `unadjustedMovement`; SDL's native
raw-input hints do not configure the browser's Pointer Lock options. Unsupported
raw input retries ordinary capture, and intermediate error events do not abort
that retry. Permission failures still reach the normal recovery UI. Native
input and touch controls retain their existing paths; mouse deltas are neither
clamped nor smoothed by this change.

F2's retained player toolbar offers **Download mouse diagnostics**. A passive,
session-only recorder keeps at most 1,024 locked mouse events and 512 frame
samples (at most about 60 per second), recording delivery age, deltas, heading,
frame gaps, canvas scaling, request mode and runtime identity. Pausing freezes
frame history until resume, so opening controls cannot erase the incident.
High-frequency motion reuses typed-array storage. No keys, world positions,
ROM/save contents or uploads are involved; nothing persists across reload.
The toolbar wraps on narrow screens.

Investigation: both normal 40-count movement and the same input across a 250 ms
main-thread hitch turn Bond about 2.6 degrees, with no motion replay afterward.
This does not reproduce the reported intermittent physical-mouse snap or prove
that acceleration caused it. The raw-input setup mismatch is corrected; the
downloadable trace supports identifying browser spikes versus game rotation
if it recurs. Unit checks cover raw/legacy/unsupported/denied capture and error
ordering; private real-ROM audits exercise conservation, Watch recapture and
diagnostic export. Evidence is local under `build/web-mouse`.
The private direct-stage harness waits for normal menu initialization instead
of adopting uninitialized zero volumes at tick 1. Optimized Edge testing passed
movement, turning, nonzero Web Audio, focus pause/resume without a stuck key and
watch input recovery. Installed Chrome 155 passed the same optimized checks.
Normal Edge startup/menu navigation rendered 780 frames without a runtime error;
the file/mission menu screenshots were visually reviewed.
New runtime counters/coordinate getters and an isolated QA audio tap support
these measurements; the audio observer never enters the public runtime bundle.

The first full core link exposed cross-translation-unit signature mismatches
that trap under Wasm. A Clang AST recovery tool records real definition types
in generated browser declarations instead of relying on implicit C calls.
The platform also declares missing hosted-library interfaces and separates the
engine's `strtol`, ctype and fixed-point inverse-trig symbols from hosted SDK
functions. Corrected the vertex allocator
callback's declaration and pointer return, watch model transform wrappers'
floating-point returns, and unused extra/missing arguments in legacy ROM/debug
calls, including the positioned-joint callback. Texture-bank stage restoration
now snapshots each declared object with its real size instead of relying on
GCC's ordering of independent globals; Clang/Wasm exposed the prior pointer-as-ID
corruption. Added texture/DMA boundary checks and Wasm symbol-size contracts.
These are ABI/layout corrections; native hand geometry/material contracts and
the fork's comparison baseline remain unchanged. Native ADS, wardrobe, HUD,
state and the new image-bank regressions passed for the combined changes.
The full Windows rebuild and required native gallery regeneration passed: all
72 views/35 icons were repeatable with zero changed image cells; representative
pistol/rifle ADS references were visually reviewed and staged freshness verified.

New browser tooling supplies immutable SDK builds, optional private-ROM core
smokes, CMake presets, real-Clang declaration recovery and a local Playwright
runtime audit. No ROM is copied into the output directory or uploaded. A pinned
`web/` Bun subpackage adds strict source type checking and synthetic ROM/backup
boundary tests. The backup format allowlists campaign EEPROM, profiles, device
bindings, settings and custom controller layouts; it rejects ROMs, suspend
images, traversal, duplicates, invalid sizes and checksum damage. The launcher
now connects these adapters to actual game-file durability.
The launcher's central action changes from Choose ROM to Play as soon as a
selected or remembered ROM passes validation. Its copy confirms the ROM is
loaded, and Play uses the same engine-readiness gate and startup handler as the
lower launch bar. `web/src/player.tsx` owns this UI; the private
`web/tools/launcher-game-audit.mjs` covers first selection, central-button startup,
recall after refresh and returning to Choose ROM after removal. TypeScript,
production assembly/allowlist, launcher UX and actual-ROM checks validate this
follow-up; no game/render source changes are involved.
Both the launcher and room ROM inputs omit HTML `accept` filters: iOS Files can
disable unregistered `.z64`/`.v64`/`.n64` extensions when a filter also includes a
recognized extension such as `.bin`. Selection permits any file; the existing
12 MiB size, N64 header/byte-order and normalized US-release SHA-256 checks
remain authoritative before a ROM can be remembered or played. Save-backup JSON
selection keeps its separate filter. The UI audits exercise both real chooser
buttons, assert no `accept` attribute and verify invalid files still fail.
Synthetic ROM tests also reject misleading `.z64` names across cloud MIME types.
TypeScript, 122 unit tests, production assembly/allowlist and scoped formatting
pass, as do the updated Edge launcher and desktop WebKit room audits.
This fixes the site's picker restriction; actual iPhone/iCloud selection still
requires device confirmation and does not imply mobile gameplay acceptance.

The separate IndexedDB ROM adapter snapshots original byte order in a Blob;
deleting it is independent of save files. A named Web Lock excludes a second
save writer, and a serialized synchronization queue retains dirty revisions
after errors, reports failure and supports retry. ROM-free browser integration
passed reload/original-byte preservation, aborted-write preservation, deletion
and cross-tab lock transfer; three queue tests passed. Actual campaign/profile/
settings reload now passes the private launcher audit.
The IDBFS adapter now mounts/restores before creating the runtime alias and
tracks writable closes, renames and deletes. Monotonic modification times keep
same-millisecond writes distinct. Backup replacement rolls back the prior memory
snapshot on failure and is refused after main starts, since the game caches its
EEPROM independently. A small ROM-free CMake fixture proves real C stdio writes
through the SDK filesystem, reload, writes during synchronization and backup
round trips. Injected synchronization/partial-write failures preserve the prior
files in memory and after reload. These are synthetic-data tests, not actual
campaign or host-quota-exhaustion validation. The video target exports IDBFS.
The inherited compiled logo payload required a ROM-backed replacement before
Pages publication.
The deployment slice now replaces that payload for web only: a ROM-free generator
retains typed display-list commands but creates 38 uninitialized texture/color/
vertex arrays. Startup copies their data from the player's ROM with validated
bounds and host endian conversion before the existing texel fixups. Native
builds still select the original asset source. All 38 arrays matched the private
stock ROM; five generator/binary-policy tests and native/Wasm converter checks
passed. Original signatures for all 32 substantial texture/vertex arrays are
absent in the final Wasm in both byte orders. The strict audit passes 272/272
sources, including build-tree generated files; ten audit/tooling tests pass.
Native ADS/wardrobe/HUD/state/image-bank/collision/logo regressions pass. Both
full native gallery passes reproduced every view/icon with zero changed image
cells; representative pistol/rifle ADS and freshness/integrity were reviewed.
Assembly now rejects original-logo source selection, compiled ROM fallback or
weapon-icon definitions and initialized generated logo arrays. A separate exact
public-file allowlist/digest verifier excludes local captures, ROMs and extra
build files. Runtime, renderer, font and frontend dependency notices are assembled
with the site. The pinned Pages workflow builds/tests PRs and deploys successful
main builds with write/OIDC permissions confined to its deployment job. Only
explicit public build-provenance environment fields enter the SDK container.
The final project-path artifact passes Edge's full real-ROM launcher/storage/
capture/audio/focus/watch audit and confirms the ROM-backed logo initialized.
Actions-based Pages configuration originally used
`https://prizz.github.io/Project-Midas-ADS/` with HTTPS enforced; FORK-002 records
its rename to `https://prizz.github.io/Iron-Sights/`. First CI
publication succeeded in run `40145610255` at clean commit `2360bc8`; the Windows
and Bright Builds workflows also passed. Its live manifest carries truthful CI
provenance. A real update to `e4a81be` (Pages run `40146369375`) advanced the active
watch from frame 2,820 to 32,820, recovered gameplay capture and exactly preserved
campaign/profile/settings files across fresh initialization. Actual backup restore,
ROM recall/removal and save preservation passed without uploads/page errors.
An isolated Linux
Chromium run also passes the project-path launcher, ROM storage, C/IDBFS and ten
GPU sampler checks with container networking disabled.
Browser audit tools select Chromium/installed Chrome/Edge, Firefox or WebKit,
and an isolated local server serves only the assembled site. Initial WebKit
capability initialization passes. Firefox 157 initializes under Linux Xvfb/Mesa
llvmpipe after its Windows executable failed to launch and its Linux headless
run lacked WebGL. Neither is claimed as completed browser/gameplay compatibility
yet. The tracker records the isolated browser image digest and environment.
The next compatibility slice fixes Gecko's global report of an expected Web
Locks callback throw by rejecting the caller directly. Firefox's full launcher
UX passes under Linux Xvfb; actual Dam reaches gameplay but isolated audio is
still under investigation. WebKit's Windows IndexedDB backend rejects Blob/File
preparation, so remembered ROMs prefer Blob and retry clone/unsupported/unknown
preparation errors as an original-byte snapshot in the same schema-1 row.
Quota, permission and explicit abort failures do not trigger that fallback.
Existing Blob rows remain readable; byte rows reconstruct a Blob for normal ROM
validation. Browser storage tests preserve original bytes after mutation/reload,
and WebKit's complete ROM-free UX now passes. An opt-in private deployment audit
keeps an actual watch animating through a changed runtime version and then
requires capture recovery and identical reloaded save files. Its outcome is
still pending; it is not part of the public launcher.
The next compatibility checks identified a separate browser input failure:
SDL gamepad initialization could return before installing the keyboard/console
event watch. Web builds now continue keyboard/mouse assignment when the optional
Gamepad API is unavailable; native initialization behavior remains unchanged.
Private launcher QA can remove that API (`MIDAS_NO_GAMEPADS=1`) and requires the
fallback log plus working native profile/capture/watch behavior. The optimized
build passes all 272 strict callback checks and the full actual-ROM audit with
the Gamepad API deliberately removed. Firefox repeats its full actual-ROM audit
through the checked-in container/audio helpers. Native regressions pass, and
both complete gallery passes reproduce every view/icon with zero changed image
cells; freshness/integrity and eight gallery tests pass. WebKit's native profile
input is repaired, but that Windows runner lacks Web Audio and cannot complete
capture recovery; its gameplay remains unaccepted. A private mission sampler and whitelist-only
prototype stage query cover eight representative solo spawns, ADS, firing,
audio and rendering. The first sweep passed all eight in Edge, with local
software-renderer samples of roughly 49–60 rendered tasks per second and
730726400-byte linear capacity. These are short smoke checks, not mission
completion, resident-memory measurements or hardware performance promises.
A pinned optional browser-test image adds a local PulseAudio null sink; its
explicit Unix socket enables Firefox audio in isolation. A standalone oscillator
probe separates host-audio readiness from the game's mixer. A compatibility
runbook records the tested browser/mission matrix, measured limits and explicit
icon/offline/suspend/threading deferrals. Root README and About chrome link the
live preview and notes; Safari is visibly experimental. Final compatibility
commit `2c890b2` passed Pages `40148810530`, Windows builds/provenance `40148810523`
and Bright Builds `40148810562`. Its clean CI runtime `6521ef4a7a8c672b` passes
the full live-site actual-ROM audit with gamepads deliberately unavailable:
audio/capture/focus/watch, durable campaign/profile/settings, backups and ROM
recall/removal all pass without page errors or uploads. The accepted preview
milestones are complete; no private evidence is published.
The following launcher slice now builds locally with SolidJS and commit-pinned
MysticUI/Tailwind. It adds file/drop selection and ROM remembering, typed engine
and capture states, visible download/compile/save stages, backup controls with
replacement confirmation, storage protection and fullscreen. A static assembler
allowlists the runtime/config outputs, uses immutable content-versioned paths,
records the game's existing generated build metadata and verifies the downloaded
Wasm size/digest. Native profile filename rules now preserve valid dots,
punctuation and Unicode within the native byte limit. Manifest parsing rejects
malformed provenance and unsafe link schemes. Empty restores regain browser
defaults when Play starts. The launcher surfaces game-start failures and retains
save downloads. New sources use pinned Prettier 3.9.10 with a local configuration.
ROM-free UX acceptance passes invalid files, restore/cancel/download, denied
storage protection, fullscreen, cross-tab retry, remember preference reload and
damaged-ROM removal. An injected quota-style IDBFS abort preserves the prior
snapshot and exposes working Retry; actual host quota exhaustion is not claimed.
The private launcher audit has preserved real campaign/profile/settings bytes
across reload. Edge 156 and Chrome 155 pass normal-menu Dam startup, capture,
nonzero audio, focus pause/resume and watch release/recovery. Chrome additionally
round-trips the actual game backup through the restore UI. Real ROM removal
preserves save files. Launcher/game/watch/repeat-launch screenshots were reviewed;
private evidence stays local. No deployed site is claimed. Strict TypeScript,
62 unit tests, storage/IDBFS integrations, formatting and static assembly pass.
AGENTS now documents the root CMake versus browser subpackage commands.

Recorded the user-approved browser target design and six milestones so later
sessions can continue from repository-owned evidence. The planned target keeps
CMake, uses Emscripten/Wasm32 and WebGL 2, starts single-threaded, accepts a local
ROM, persists campaign/profile/settings data in browser storage, supports backup
download/restore and deploys successful `main` builds to GitHub Pages. Native
suspend points require separate browser work; optional icons/offline support
follow the playable/persistence/deployment gates. These are planned fork
additions, not inherited upstream capabilities or a working browser release.

The tracker uses stable milestone blocks with explicit completion criteria,
status, evidence and next actions. AGENTS links the plan and requires relevant
progress updates before handoff. A separate ROM-free CMake probe and Docker
entrypoint now investigate the Wasm ABI and address-layout constraints without
changing the native game target. The SDK is pinned to Emscripten 6.0.13 and its
image digest. A compile-only survey uses the real headless CMake source set,
records native-build errors, removes explicitly listed native-only flags for
the survey and records remaining failures per source. Three inherited C warning
classes are demoted for this diagnostic survey and reported in its summary;
the results do not establish link or gameplay compatibility. Runs disable
container networking and retain local logs under ignored `build/web-spike`.
Existing native and asset ownership contracts continue to apply.

**Sources:** [root CMake](../CMakeLists.txt), [presets](../CMakePresets.json),
[Emscripten platform](../cmake/emscripten.cmake),
[browser adapters](../port/web/runtime.c), [suspend gate](../port/web/state.c),
[ABI declarations](../port/generated/web_prototypes.h),
[declaration generator](../scripts/port/web_prototypes.py),
[runtime builder](../scripts/port/web_build.py),
[core smoke](../scripts/port/web_core_smoke.mjs),
[runtime runbook](../scripts/port/web_runtime.md),
[native symbol/segment adapters](../port/src/segments.c),
[scheduler](../port/src/pcsched.c), [startup](../port/src/main.c),
[GL backend](../port/fast3d/gfx_opengl.cpp),
[SDL backend](../port/fast3d/gfx_sdl3.cpp),
[keyboard/controller startup](../port/src/input_pc.c),
[bank reset](../src/game/image_bank.c), [bank objects](../assets/oddtextures.c),
[model ABI](../src/game/model.c), [vertex callback](../src/game/chr.c),
[watch transforms](../src/game/bondinv.c),
[browser tooling](../web/README.md), [ROM codec](../web/src/rom.ts),
[raw mouse capture](../web/src/mouse-lock.ts),
[mouse diagnostics](../web/src/mouse-diagnostics.ts),
[mouse unit regressions](../web/src/mouse-lock.test.ts),
[capture regressions](../web/src/capture.test.ts),
[mouse gameplay audit](../web/tools/mouse-input-audit.mjs),
[Start/Enter gameplay audit](../web/tools/start-input-audit.mjs),
[player controls](../web/src/player.tsx), [player layout](../web/src/player.css),
[runtime interface](../web/src/runtime-types.ts), [capture lifecycle](../web/src/capture.ts),
[backup codec](../web/src/backup.ts),
[ROM storage](../web/src/rom-storage.ts), [writer lock](../web/src/user-lock.ts),
[sync queue](../web/src/sync-queue.ts), [browser storage audit](../web/tools/storage-audit.mjs),
[persistent files](../web/src/persistent-files.ts), [runtime boundary](../web/src/runtime-types.ts),
[filesystem fixture](../web/tests/filesystem.c), [filesystem
audit](../web/tools/filesystem-audit.mjs),
[launcher](../web/src/app.tsx), [engine](../web/src/engine.ts), [capture
controller](../web/src/capture.ts),
[ROM lifecycle](../web/src/rom-manager.ts), [site assembler](../web/tools/build-site.ts),
[ROM-backed logo](../port/web/logo.c), [logo generator](../scripts/port/web_logo.py),
[logo regressions](../scripts/port/test_web_logo.py),
[runtime policy](../web/tools/runtime-policy.ts), [public artifact
check](../web/tools/verify-site.ts),
[Pages workflow](../.github/workflows/web-pages.yml),
[compatibility evidence](../scripts/port/web_compatibility.md),
[mission audit](../web/tools/mission-audit.mjs), [audio
probe](../web/tools/audio-capability-audit.mjs),
[isolated audio helper](../web/tools/with-browser-audio.sh),
[Linux game audit](../web/tools/linux-game-audit.sh), [test-host
image](../web/tests/Dockerfile.browser-audio),
[sampler GLSL](../port/web/sampler.glsl), [focus adapter](../port/web/lifecycle.c),
[runtime audit](../web/tools/runtime-audit.mjs), [menu audit](../web/tools/menu-audit.mjs),
[collision regression](../scripts/port/test_stan_callbacks.c),
[accepted plan](../scripts/port/web_target_plan.md),
[milestone tracker](../scripts/port/web_target_progress.md),
[spike runbook](../scripts/port/web_target_spike.md),
[spike runner](../scripts/port/web_spike.py),
[compile survey](../scripts/port/web_spike_audit.py),
[SDK pin](../scripts/port/web_toolchain.json),
[probe build](../scripts/port/web_probe/CMakeLists.txt),
[ABI/address probe](../scripts/port/web_probe/probe.c),
[tooling tests](../scripts/port/test_web_spike.py),
[session guidance](../AGENTS.md#repo-local-guidance).
**Validation:** Root Wasm core and video targets compile/link. Both final link
optimization levels 0 and 2 passed the private stock-ROM Dam smoke for 360 pumps
(62 and 59 graphics tasks respectively), with startup layout checks and
536870912-byte linear capacity. Linker signature warnings are fatal. The video
prototype ran in Windows Edge 156/SwiftShader past 720 pumps/713 graphics tasks,
sampled 57 fps/57 tps after startup and used 730726400-byte linear capacity;
these are local observations, not browser-matrix or resident-RAM claims. Native
ADS/wardrobe/HUD/state tests, native and Wasm image-bank reset tests, 15 Python
tooling tests and 33 browser codec tests passed. Private local ROM validation
passed all three byte orders with in-memory copies. Strict TypeScript checking
passed; dependency declaration checking is skipped for Bun/Vite's conflicting
ImportMeta declarations, as documented in `web/README.md`. The Windows native
build, repeated native gallery, seven gallery tests and gallery integrity/
freshness checks passed. A fresh AST scan reproduced the 205-record generated
header/report exactly. The web preset configured with the SDK toolchain; its
generator uses ordinary platform discovery because the pinned SDK image does
not include Ninja. Documentation formatting, local links and whitespace checks
passed. The standards checker passed with documented inherited size exceptions.
The current ROM-free survey passed its ordinary root build and 259/259 source
compilations, superseding the initial 246/257 compile-only result. Its build
result field is now `root_cmake_build_returncode`, replacing the misleading
native-prefixed name from before the root Emscripten branch existed.
The following prototype slice also passed all 271 strict callback-audit units,
17 Python tooling tests, eight gallery tests and ten GPU sampler cases. Native
ADS/wardrobe/HUD/state/image-bank/collision regressions and the Wasm collision
regression passed. Windows rebuilt and the 72-view/35-icon gallery repeated with
zero changed cells. Optimized Edge 156 measured 443 units of keyboard motion,
1.2 degrees of mouse turn, Web Audio peak 0.21, zero unfocused simulation steps,
31 resumed steps and 1.19 units idle drift; watch capture recovered. These are
local headless software-renderer observations, not a complete browser matrix.
After the capture-owner correction, three fast-link runs, two optimized Edge
runs and one optimized Chrome 155 run passed the complete audit with no rejected
capture requests. The final optimized measurements were about 435 units of
motion, a 1.2-degree turn, audio peak 0.22, zero unfocused steps, 31 resumed steps
and 0.70–1.32 units idle drift. The audit uses existing invisible/invulnerable
diagnostics and a fixed seed to isolate input from enemy impulses; normal
launches retain ordinary gameplay. All 36 codec/queue tests, browser ROM/lock
tests and the real IDBFS fixture passed. Native references were regenerated
again after the final C changes, with zero changed cells and fresh metadata.

The initial pinned Wasm ABI/address probes passed under Node. The
diagnostic headless-source survey compiled 246/257 units and recorded 11 failures;
the unmodified root build failed on native SSE flags. Those initial checks did not claim a
full Wasm link, browser gameplay or deployment. Seven ROM-free tooling tests
passed, including command preservation, immutable SDK validation and failed
survey reporting. Both probes reproduced their results on a repeated run.
Python compilation, pinned GFM/frontmatter formatting, relative links and Git
whitespace checks passed for that earlier tooling-only commit. It changed no
native game/render inputs; the current runtime/shared ABI work does and follows
the required native build/gallery workflow.

**Browser CI speed attempt, reverted (2026-11-06).** At the owner's request
two changes were tried and removed after measuring them on GitHub. Before: the
workflow took 7 min 38 s; its test step 242 s (room audit 164 s, startup 57 s,
the other five about 20 s) and its build step 158 s (SDK pull 33 s, compile
and link 90 s, logo audit 32 s). (1) Running the audits side by side: all three
lanes at once failed the touch audit's check right after a `touchCancel`
(`touch-ui-audit.mjs`, movement `[0, 1]` instead of `[0, 0]`, run
42279844036) while the room audit's software WebGL kept every core busy; with
the quick audits first and only room and startup together, the room audit took
248 s and the step 268 s, slower than running them one after another, since
both render the room in software on the runner's four cores. (2) A compiler
cache (ccache 4.14.2's static binary, pinned by SHA-256 and mounted into the SDK
container through `EM_COMPILER_WRAPPER`, `web_build.py --ccache`): locally a
rebuild into an emptied folder hit 302 of 306 compiles and fell from 654 s to
266 s, but on CI the build step went from 158 s to 149 s with the cache filled,
within noise (the link and Wasm optimization dominate there), and the
filesystem fixture's build got 27 s slower. Both were removed (the workflow
step, `web_build.py`, `web_toolchain.json` and `web_runtime.md` are back to
their earlier form; `web_ccache.py` and its test are deleted). Then untested
whether the touch-cancel failure is only a test race or a real stale-movement
race on slow devices: investigated in FORK-028, which found no way for the
controls to keep movement after a handled cancel and made the audit wait for
each state. Remaining browser costs are the room audit's software
rendering and the link; a faster room audit would need fewer room loads or a
smaller viewport.

**Headless core link repaired (2026-12-19).** `web_build.py core` had stopped
linking: `wasm-ld` reported ten duplicate symbols (`portVideoKbdDigitalMove`,
`portHudWideCfg`, `portHudWideAdopt`, `portInputLayoutInUse`,
`portInputLayoutShown`, `portInputDeviceModeRaw`,
`portVideoBindsResetDefaults`, `portInputPadResetDefaults`,
`portPlayerCrosshairOwn` and `portPlayerCrosshairSet`). The core build
compiles [the headless stubs](../port/src/headless_stubs.c), as every
headless build does, and also compiled `port/web/headless.c`, a browser-only
file from 2026-10-24 that gave the ROM smoke the same option and input
adapters. Commit `9e5d38b4` (2026-10-30) added those ten to the shared stubs
for the native headless build, and nothing built the core afterwards, so the
link failed unseen from then on. Fix: `port/web/headless.c` is removed and
[the Emscripten configuration](../cmake/emscripten.cmake) no longer adds it,
so the core takes the adapters from the shared stubs as the native headless
builds do. The eleventh function the file had, `portPlayerCrosshairColor`,
comes from the weak default in `port/src/libultra_shim.c`, again as it does
natively. The removed copies differed from the shared ones only in keeping
the HUD width and each player's crosshair colour once set, in returning -1
instead of 0 for a device's mode and in `"None"` without its line break; the
smoke sets and shows none of these. The video build and the native builds
never compiled the file. Validation (2026-12-19, local, on `0d22fee3` with
this change): `web_build.py core` links, and its smoke with the private
stock ROM reached Dam and the 360-frame limit (254 graphics tasks, exit 0);
`web_build.py video` builds and passes its logo check; the 32-bit Windows
build (`worktree_build.py`) builds; the 64-bit gate compiled 401 and 452
files of `build/lp64/gate` and `gate-video` with none failing, its narrowing
and unprototyped checks, `lp64_casts.py check`, `lp64_overlays.py check
--no-defects` and `test_headless_configure.sh` pass. The two changed files
are deferred-tier gallery inputs, so the review gallery was regenerated with
the worktree's executable: zero changed image cells. Before the change the
same core build failed with exactly those ten errors.

No workflow builds `core`: the Pages workflow builds `video` and `files`,
and the smoke needs a ROM, which CI never has. With the adapters in one file,
CI's native headless links (the tests job's `build/lp64/diag` leg, the
link-time trees and the macOS and tvOS headless builds) now catch a missing
or doubled stub in shared code. What only a core build would catch is a
fault in the headless configuration's browser-only parts: `port/web/state.c`,
`runtime.c` and `logo.c` without video, a call from shared code under
`GE_WEB` to a function only the video build's browser files define, and the
core's link options. A clean local core build took 132 s at the default link
optimization (eight jobs, Docker on Windows) and a relink at `--link-opt 0`
24 s; for scale, the Pages workflow's video compile and link took 90 s on
GitHub in November. A CI step for it was not added: that is the owner's
choice.

**Mouse and Start audits' startup (2026-12-19):** `mouse-input-audit.mjs`
and `start-input-audit.mjs` had stopped at startup since the browser's icon
stage; FORK-019 has the cause and the shared start they now call. On the
runtime built from commit `12176e5b`, in headless Chrome, the mouse audit
passed three runs (the known motion turned Bond 4.0 degrees with and
without the 250 ms hitch, with raw capture requested) and the Start audit
two. Each still fails when the page keeps that input from the game.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Tasks 1, 2 and 5):** the
browser build links SDL 3.4.18, built from source by
`scripts/port/web_build.py` with the pinned toolchain and no threads
(`-DSDL_PTHREADS=OFF`), where it had taken the toolchain's SDL2 port
(`--use-port=sdl2`). The tool checks the archive against the SHA-256 the
Linux build pins, downloads it only when `build/web/downloads` has none
with that hash, builds the library once into the toolchain's cache volume
(about 20 seconds) and runs every container without a network.
`cmake/emscripten.cmake` takes the library from `SDL3_WEB_ROOT` and fails
the configure without it; `runtime-notices.txt` carries SDL's licence. Six
functions upstream 1.1.0 calls without a prototype joined
`port/generated/web_prototypes.json` (211 declarations), since WebAssembly
refuses a call whose signature differs; `port/src/romdata_tables.c` is
compiled without that header, because upstream's serve list declares three
tables as bytes that the header's types declare as records.
`portInputMouseLocked`, which only the browser's menus call and which was
lost when upstream broke up `input_pc.c`, is in `port/web/lifecycle.c`,
whose focus code now calls SDL 3.4.18's internals.

- **The save.** The page keeps and backs up upstream's text save,
  `Data/Saves/midas.sav`, beside the cartridge save it is made from
  (`web/src/backup.ts`, `persistent-files.ts`): a backup takes it only
  when it has no NUL byte and a `[folder1]` to `[folder4]` heading, the
  desktop backup's rule, and a restore also removes the writer's `.bak`
  and `.tmp`, so that the game cannot bring back the save before the
  restored one. A player's storage from before the merge has only
  `eeprom.bin`: a backup exported from `main`'s build and imported into
  the branch's came back with `eeprom.bin` unchanged and a whole
  `midas.sav` of 407 bytes beside it, the game's log saying it had
  imported the one into the other.
- **The file screen's buttons.** `frontWebFileMenuMetric`, which tells the
  page that the file screen is up and where its buttons are, is in
  `src/game/front.c` again. UPS-002 had carried it into
  `src/game/ups_menus_front.c` beside copies of two of `front.c`'s
  variables that nothing sets, so the page was never told and never showed
  Import Save and Export Save. Those copies, and four more unused ones
  there, are left for the menus' stage.
- **Fullscreen.** In a page the game no longer asks SDL for fullscreen.
  SDL3's own borderless mode, which the branch uses on Windows and Linux,
  puts the canvas alone in the browser's fullscreen at the player's next
  key or tap, over the page's buttons and touch controls; that happened
  whenever `midas.ini` had no `fullscreen=windowed`, as a backup brought
  from the desktop game has not. `borderless_emulated` in
  `port/fast3d/gfx_sdl3.cpp` answers true under `__EMSCRIPTEN__`, as it
  does on the Mac, so the borderless mode only sizes the window, as before
  SDL3. The page's own fullscreen button is as it was.
- `scripts/port/test_web_logo.py` expects the logo's pointers in
  upstream's `PORT_DLPTR` form, and `web/tools/file-menu-save-audit.mjs`
  and `launcher-game-audit.mjs` look for `midas.sav`.

The runtime is 4,899,489 bytes, where `main`'s is 4,228,675. Checked on
this laptop (2026-12-29). On the final runtime: `web_build.py video`; the
type check and the 320 unit tests; `verify:site`; CI's eight site tests in
headless Chrome (launcher, room, startup, stage, touch, storage,
filesystem, sampler); with the builder's ROM, the launcher's game audit
and the file screen's save audit, which fails on the two faults above and
passes with them fixed, as it does on `main`'s build; `test_web_logo.py`
and `test_web_logo.sh --web`, `test_web_touch.sh`, `test_web_spike.py`,
`test_web_prototypes.py`, `test_web_menu_pointer.sh`,
`test_save_transfer.sh` and `native-backup-audit.ts` with the new save in
its files. Before the last two fixes, and not run again after them:
`web_build.py video --callback-types` (455 of 455 units) and `files`. The
32-bit Windows game is the same in loaded code and data with these changes
as without (`compare_win32.py commits HEAD WORKTREE`), and the 64-bit gate
compiles 447, 566 and 519 files with none failed (`narrowing` 0,
`unprototyped` 1 allowed). `web/tools/runtime-audit.mjs`, which no workflow runs, fails
the same way on `main`'s build and was left. Nothing was deployed, and no
tablet, phone, touch screen or controller has played this build.
