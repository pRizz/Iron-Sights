# FORK-002 — Fork identity and gameplay documentation

**Status:** Implemented.

Named this independent fork **Iron Sights** (formerly **Project Midas ADS**),
retaining its Project Midas upstream link, license/credits and documented aiming,
movement and HUD features. The repository is `pRizz/Iron-Sights` and its Pages
path is `/Iron-Sights/`. Current README/contribution/release/browser references,
repo-specific badge URLs, source/provenance links, ZIP name, Windows manifest,
native window/About/icon-preparation/startup copy, browser metadata/chrome/CRT
and gallery title use the new identity. The ZIP is
`Iron-Sights-windows-x86.zip`; its Windows player is `IronSights.exe`, superseding
the earlier `ProjectMidas.exe` filename. Linux/Steam Deck now produce `IronSights`,
superseding `ProjectMidas`; README, gallery capture and manual release bundles/
Deck launcher use that filename together. The `ge` target, internal map/resource
names and deployed Wasm filenames remain stable.
Project Midas fork attribution remains visible in native startup/About and
browser startup/footer. Older dated evidence below retains its historical name.

The reference-audit follow-up repairs the optional C# launcher's native artifact
discovery and messages, the AI linter's default Windows path, and the Natalya
vision rig's checkout root, executable/process guard and ignored log location.
The rig supports Windows/Git Bash and Linux, accepts `GE_TEST_EXE` for another
build, and propagates game failures. Portable controller/ROM/input comments now
refer to the game executable; Windows crash-debugging examples use its actual
filename. Browser package/plugin
names use Iron Sights. Existing upstream attribution, history, file-format and
storage identities remain intact; the inherited application icon is deliberately
unchanged for a later asset discussion. Room-model metadata is covered by FORK-025.
The optional launcher (`tools/GELauncher.cs`), [AI linter](../scripts/port/ai_lint.py),
[Natalya rig](../scripts/port/nat_test.sh) and
[launcher regressions](../scripts/port/test_native_tool_launchers.py) retained their
existing debug environment contracts. The optional C# launcher is no longer
in the repository: upstream's 1.1.0 Cleanup commit deletes it, and the fork
removed its renamed copy with that merge on 2026-12-27 (owner decision;
[FORK-148](FORK-148.md), UPS-001). Nothing built, shipped or tested it. Its
options dialog edited `midas.ini`, which the game's menus edit; its mission,
difficulty, cheat and debug pickers set environment variables (`GE_STAGE`,
`GE_DIFF`, `GE_CHEATS` and others) that the game still reads when they are
set by hand. What this entry says of it below is evidence from before the
removal. Local validation passes Windows, Linux
i386 and optimized Wasm builds, 148 browser tests, type checking, exact public
allowlist/digest verification, seven launcher subprocess tests, five distribution
tests and native Start/upstream checks. The C# launcher compiles and passes
Windows/Linux/missing-build discovery fixtures; the AI linter checks 18 lists
without errors. The current Windows ZIP has the renamed executable and corrected
shipped help, with every checksum verified. Edge room/startup audits pass; model
comparison proves only the controller generator label changed. Full manual
Linux/Deck packaging and physical Steam Deck execution are not claimed.
Private evidence is under `build/reference-cleanup`, `build/web-room/audit` and
the ignored gallery capture directory. Both independent gallery passes reproduce
all 107 PNGs byte-for-byte; the source fingerprint is refreshed and visual review
confirms the unchanged room and native presentation. Eight gallery workflow
tests pass. Release-path traversal/rooted-name rejection checks also pass.

The Windows filename follow-up updates the CMake output, release allowlist and
EXE attestation, first-launch worker copy/command, crash module name, shader/icon/
gallery/runtime audit tools and current player/developer instructions together.
The credits heading, prototype page, contribution heading, Data/Mods instructions,
settings help and notice headings identify Iron Sights. Credits explicitly say
it is a Project Midas fork, retaining the original developer, artwork and tester
attributions; inherited contribution guidance and license notices remain credited.
The font audit includes Credits and disables its render thread so a simulation
frame limit cannot finish before the requested rendered capture.

Validation passes native Windows and optimized Wasm builds, 146 browser tests,
type/site-policy checks and browser startup recovery. Five distribution tests
require `IronSights.exe` and reject a stale `ProjectMidas.exe`; the actual local
player ZIP has the new executable/instructions and every checksum verifies.
The renamed helper successfully prepares all 35 native images. Both independent
gallery passes reproduce all 107 game images unchanged, with fresh source metadata.
Credits captures fit both native and enhanced fonts, preserving every attribution.
The native Start/HUD/upstream regressions and eight gallery workflow tests pass.
Private logs/captures are under `build/ironsights-exe*` and
`build_win/font-audit-Credits-*`.

The browser's deployed ROM database, remember preference, user-files mount,
lock and backup-format identities are deliberately unchanged. Both Pages paths
share the `https://prizz.github.io` origin, preserving cached ROMs, campaign saves,
settings and old backups without migration code. The private
[rename audit](../web/tools/rename-storage-audit.mjs) exercises old/new paths on one
origin, byte-preserving export/restore and remembered-ROM autostart. The accepted
web plan and WEB-010 track this follow-up and verification. GitHub repository
redirects preserve source links; former Pages paths are not assumed to redirect.

Rename validation passes Windows/optimized Wasm builds, 146 browser unit tests,
type checking, exact public allowlist/Wasm digest, native Start/HUD/ADS/upstream
integration checks and five distribution tests with the new ZIP/metadata names.
Edge's private real-ROM rename audit preserves exact EEPROM/settings exports
across both paths, reads the deployed ROM namespace and automatically starts the
remembered ROM at the new path. Windows UI review confirms the Iron Sights title,
Classic hub entry/back route and reachable Video 2/2 without a Classic tab.
The gallery's two independent passes reproduce all 72 views and 35 icons unchanged;
only its title and source fingerprint change. Diagnostics remain private under
`build/iron-sights` and `build_win/iron-sights-menu-audit`.

The README features the promo video directly under the fork's introduction, ahead
of the downloads, using YouTube's hosted thumbnail so no game image is committed.
It keeps a text link to the earlier ADS video, and replaces the former "Watch the
latest gameplay demo" section and its committed
`.github/images/iron-sights-gameplay-thumbnail.png`.
The README introduces the fork, puts the Windows ZIP download and three-step
setup straight after the video (FORK-018), prominently links this full
inventory near the top, and summarizes ADS, sniper zoom, sprint, smoother
sights/combat feedback, objective alerts, the weapon strip, adaptive
health/armor, solo suspend points, and mission timer/selection cheat-target
and earned-status hints. It also highlighted enhanced community fonts until
FORK-021 was removed.
Contributor inventory-maintenance instructions sit under
Contributing, alongside the existing contribution links.

**Sources:** [README.md](../README.md),
[settings reference](../tools/midas_ini_help.txt).
**History:** `9e46d0d`, `aefb55a`, `74ce634`, `5edcf1a`, `4e37864`.
**Verification:** README video/image targets and documented settings.
