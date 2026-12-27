# Iron Sights download counts

Counted every night from the files of [pRizz/Iron-Sights's releases](https://github.com/pRizz/Iron-Sights/releases) by `scripts/port/download_stats.py` on `main`. This branch holds nothing else, and a person never edits it.

![Downloads of the game's packages over time](downloads.svg)

As of 27 Dec 2026:

| Platform | Downloads |
|---|---:|
| Windows | 5,240 |
| Linux | 4,637 |
| Steam Deck | 2,143 |
| macOS | 425 |
| **All game packages** | **12,445** |

| File | Downloads |
|---|---:|
| `Iron-Sights-windows-x64.zip` | 2,880 |
| `Iron-Sights-windows-x86.zip` | 2,283 |
| `build-info.json` | 1,351 |
| `Iron-Sights-linux-i686.AppImage` | 1,315 |
| `Iron-Sights-linux-x86_64.AppImage` | 1,254 |
| `Iron-Sights-linux-i686.tar.gz` | 1,182 |
| `Iron-Sights-steamdeck-i686.zip` | 1,159 |
| `windows-x64-build-info.json` | 1,082 |
| `SHA256SUMS.txt` | 1,014 |
| `Iron-Sights-steamdeck-x86_64.zip` | 984 |
| `Iron-Sights-linux-x86_64.tar.gz` | 886 |
| `build-inputs.json` | 855 |
| `build-provenance.sigstore.json` | 848 |
| `linux-build-info.json` | 761 |
| `SHA256SUMS-linux.txt` | 697 |
| `SHA256SUMS-windows-x64.txt` | 658 |
| `linux-x86_64-build-info.json` | 632 |
| `SHA256SUMS-linux-x86_64.txt` | 483 |
| `windows-x64-build-inputs.json` | 426 |
| `Iron-Sights-macos-arm64.dmg` | 402 |
| `linux-build-inputs.json` | 226 |
| `macos-arm64-build-inputs.json` | 215 |
| `macos-arm64-build-info.json` | 206 |
| `SHA256SUMS-macos-arm64.txt` | 167 |
| `linux-x86_64-build-inputs.json` | 155 |
| `Project-Midas-ADS-windows-x86.zip` | 77 |
| `Iron-Sights-macos-arm64-update.tar.gz` | 23 |
| **Every file** | **22,221** |

A download is one fetch of a file, as GitHub counts it: a new player, the game updating itself, a mirror or a bot all count the same. The browser build is not a download and is not counted.

GitHub keeps no history, so the days before 24 Dec 2026 are an estimate: each build's downloads, placed on the day the build was released. From that day on each night's total is the one counted that night.
