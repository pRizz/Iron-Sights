# FORK-034 — Portable desktop save import and export

Windows and Linux add **Import** and **Export** directly to the
four-campaign Files screen, sharing the web target's two-row/three-column
action layout. Columns now read Import/Export, Copy/Options, Erase/Exit Game
from left to right. This replaces the original rightmost transfer column and
shortens its visible labels from Import Save / Export Save, saving horizontal
space on desktop and web. Compact column spacing keeps the leftmost icons and
labels clear of the SELECT FILE title. The title is now left-aligned at menu
x=40, approximately ten menu pixels inside the leftmost folder's edge. This
replaces the inherited desktop centre anchor and browser-specific centre
offset, preserving the existing title sizes and vertical placement. Browser
accessibility names retain the save context, and measured hit targets follow
the new positions and label widths.
The inherited upstream desktop menu has no portable JSON save
transfer. Windows uses native Open/Save dialogs; Linux launches `zenity`, falling
back to `kdialog` when unavailable, with direct argv calls and no shell. Xbox,
N64, headless and web builds do not compile this desktop adapter. No setting or
fresh-install default is added.

Exports on Windows, Linux (both zenity and kdialog) and web now suggest
`iron-sights-saves-YYYY-MM-DDThh-mm-ss.json`, using local date/time with
zero-padded month, day, hour, minute and second fields. This replaces the fixed
native filename and web's date-only filename. Desktop Save dialogs still allow
editing the suggested name. JSON `createdAt` remains ISO UTC; the web filename
and metadata describe the same export instant. The web formatter is isolated in
`web/src/backup-filename.ts`, shared by Files and legacy storage-panel exports.

The existing browser version-1 `project-midas-saves` envelope transfers exact
EEPROM, profile, device-binding, INI and custom-controller bytes both ways.
Exports flush pending profile/settings writes. ROMs, texture packs, logs,
statistics and executable-specific suspend images remain excluded. Import
validates the allowlisted paths, 512-byte EEPROM, file/total limits, canonical
base64 and per-file SHA-256, rejects conflicting Windows filename aliases, and
requires explicit full-replacement/restart confirmation. Cancellation and
invalid input leave the live data intact.

Confirmed imports are staged privately, outside the export allowlist. Restart
occurs after exit handlers have saved the old session; the next process applies
the marker before settings/profiles/EEPROM initialization. A pre-image and
journal support interrupted-restore recovery and retry; uncommitted marker
temporaries are discarded at startup. Collection/application refuse linked save
directories. An unresolved restore failure stops startup and keeps recovery
data. Desktop instances sharing one save folder must be closed before import.

Focused sources: [codec](../port/fast3d/save_backup.cpp),
[storage/recovery](../port/fast3d/save_restore.cpp),
[dialogs/restart](../port/fast3d/save_transfer.cpp),
[C interface](../port/include/port_save_transfer.h),
[startup](../port/src/main.c), [menu hooks](../src/game/front.c) and [CMake](../CMakeLists.txt).
The hosted C++ object target avoids inherited SDK header collisions. The pinned,
unmodified picojson/PicoSHA2 headers and retained notices live under
`port/fast3d/third_party`; `.gitignore` permits that focused vendor directory,
and the file-size checker excludes the upstream picojson header. Both native
packages carry `Save-Transfer-LICENSE.txt`; packaged start guides describe
replacement semantics and Linux picker prerequisites.

[Usage and verification](../scripts/port/save_transfer.md) document the public flow.
[ROM-free storage checks](../scripts/port/test_save_transfer.py) and
[actual web/native interoperability](../web/tools/native-backup-audit.ts) use
synthetic temporary files. Native-release CI runs host/i686 storage checks;
Pages CI additionally runs the actual codec comparison. Windows and Linux video
builds, host/i686 storage checks, the Windows driver and real browser codec
round trips pass locally. Actual-ROM Windows UI acceptance passes native-cursor
and mouse activation, desktop export parsed by the web codec, picker/confirmation
cancellation, invalid-input preservation, and confirmed web import with automatic
process restart, exact EEPROM/profile/INI bytes and marker cleanup. Widescreen
and 4:3 Files layouts were reviewed. Linux interactive picker acceptance remains
unverified on this Windows host. Windows-specific regressions also pass
non-ASCII filename-alias rejection and recovery after a partial replacement
blocked by a read-only file. All 36 web backup boundary tests, packaging checks,
type/scoped-format checks, nine gallery workflow tests and the standards checker
pass. The refreshed 72-view/35-icon gallery passes two independent render runs
with zero changed image cells; its source fingerprint is current.
The column/label refinement also passes widescreen/4:3 native capture review,
optimized native/Wasm builds, actual-game Edge native/direct and touch-mode
transfer checks, responsive hit targets, production artifact verification and
the ROM-free menu-pointer regression. Its gallery refresh again reproduces all
107 references across both independent runs without changed image cells.
The heading's left alignment was reviewed in native widescreen/4:3 and browser
desktop/phone captures. Native/Wasm builds, browser Files transfer acceptance,
artifact verification and pointer checks pass; its refreshed gallery again
matches both independent passes with zero changed image cells.
Timestamped filenames pass Windows/Linux builds, Windows Save-dialog review,
web type/format/build/artifact checks and all 36 backup boundary tests. An actual
Edge download verifies the local timestamp against its unchanged UTC metadata;
manual formatter checks cover zero padding and a year boundary.
Its gallery refresh matches all 72 views and 35 icons across two independent
passes with zero changed image cells.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 7) a backup also takes
`Data/Saves/midas.sav`, upstream 1.1.0's text save, and a restore replaces
it. `save_backup.cpp` accepts that file only when the game could read a
folder from it (no NUL byte and a `[folder1]` to `[folder4]` heading, the
rule of `port/src/port_save_guard.c`), beside the exact 512-byte check of
`eeprom.bin`; its `.bak` is never taken. A backup from before the text save
removes `midas.sav`, so the next start reads the restored `eeprom.bin`.
`test_save_transfer.sh` covers this (13 tests, 64-bit, in the container).
The save transfer's window code calls SDL3 since Task 9 (the parent
window from SDL's window properties, message boxes returning true on
success) and is built again, so the file select has Import and Export;
the dialogs were not opened in a run. The browser's own list of names
(`web/src/backup.ts`) is not changed yet. The text above describes the game before it.
