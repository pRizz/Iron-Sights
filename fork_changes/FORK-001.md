# FORK-001 — Repository binary hygiene

**Status:** Implemented.

Removed the tracked `tools/GELauncher.exe`, `tools/SGIImageViewer.exe` and a Python
bytecode cache. Added an ignored `quarantine/` location for pre-existing binaries
moved out of tools. The repository continues to exclude local executables,
build output and ROM-derived assets from version control. The launcher's
source, `tools/GELauncher.cs`, was removed on 2026-12-27 with upstream's
1.1.0 Cleanup commit, which deletes it ([FORK-148](FORK-148.md), UPS-001).

Local rebuilds replace executables without retaining old-build backups. The
user accepts losing compatibility with old suspend points. Obsolete game
executables and suspend images matched to those builds may be purged without
archiving or another confirmation. Keep the current main executable and its
states, unknown images, normal campaign saves, profiles and settings. The state
and HUD/mission-cheat/ADS audits and the weapon-icon generator remove their
temporary executable on exit. This supersedes briefly retaining the pre-toast executable for
older states.

**Cleanup before pushing (2026-11-14):** at the owner's request, after
`build_win` had grown to about 95 GB of audit, capture and gallery folders on
a drive with 5 GB free, AGENTS.md now requires each task to delete the
temporary files it generated outside Git before pushing (audit, capture and
repro folders, hand-gallery capture folders, temporary isolated builds,
scratch scripts), outright rather than to the Recycle Bin, which shares the
drive. It lists what stays: the main executable and the files beside it,
`build_win/Data`, settings, saves, profiles, the CMake build trees, Sentry
inputs, owner-placed files, and anything another session may use. Findings an
entry relies on belong in its text; an entry that names a removed capture
folder is updated. This replaces the earlier rule to retain audit logs and
captures. The same day's cleanup permanently deleted 1,368 items (87.8 GB) from
`build_win`: hand-gallery capture folders, finished research and capture
folders (`icon-aa`, `hd-*`, `holes-*`, `digits-*`, `weapon-icons-*` and
others), audit and repro folders from before that day, stale secondary builds
and old loose logs, images and scratch files. Today's folders other sessions
might still use, the keep list above and the owner's recordings stayed; free
space on the drive went from 5 GB to 83.7 GB. FORK-068, FORK-053 and the
other entries that named those folders now say they were removed.

**Sources:** [.gitignore](../.gitignore), [artifact rules](../AGENTS.md),
[state audit](../scripts/port/audit_states.ps1),
[HUD audit](../scripts/port/audit_hud.ps1),
[mission-cheat audit](../scripts/port/audit_mission_cheats.ps1),
[ADS audit](../scripts/port/audit_ads.ps1),
[icon generator](../scripts/port/generate_weapon_icons.py),
[state storage guide](../scripts/port/save_states.md). **History:** `29a9e6e`.
**Verification:** Git tracked-file changes in that commit. Local cleanup uses
executable/state build fingerprints and workspace-confined file paths; the
audit cleanup is checked with the isolated runtime audit. The native first-launch
icon helper also removes its temporary executable and DLL (FORK-019).
