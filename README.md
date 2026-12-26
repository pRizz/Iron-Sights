# Iron Sights download counts

Counted every night from the files of [pRizz/Iron-Sights's releases](https://github.com/pRizz/Iron-Sights/releases) by `scripts/port/download_stats.py` on `main`. This branch holds nothing else, and a person never edits it.

![Downloads of the game's packages over time](downloads.svg)

As of 26 Dec 2026:

| Platform | Downloads |
|---|---:|
| Windows | 5,057 |
| Linux | 4,510 |
| Steam Deck | 2,078 |
| macOS | 370 |
| **All game packages** | **12,015** |

| File | Downloads |
|---|---:|
| `Iron-Sights-windows-x64.zip` | 2,764 |
| `Iron-Sights-windows-x86.zip` | 2,216 |
| `build-info.json` | 1,305 |
| `Iron-Sights-linux-i686.AppImage` | 1,288 |
| `Iron-Sights-linux-x86_64.AppImage` | 1,208 |
| `Iron-Sights-linux-i686.tar.gz` | 1,157 |
| `Iron-Sights-steamdeck-i686.zip` | 1,128 |
| `windows-x64-build-info.json` | 1,037 |
| `SHA256SUMS.txt` | 980 |
| `Iron-Sights-steamdeck-x86_64.zip` | 950 |
| `Iron-Sights-linux-x86_64.tar.gz` | 857 |
| `build-inputs.json` | 839 |
| `build-provenance.sigstore.json` | 832 |
| `linux-build-info.json` | 743 |
| `SHA256SUMS-linux.txt` | 682 |
| `SHA256SUMS-windows-x64.txt` | 626 |
| `linux-x86_64-build-info.json` | 606 |
| `SHA256SUMS-linux-x86_64.txt` | 462 |
| `windows-x64-build-inputs.json` | 408 |
| `Iron-Sights-macos-arm64.dmg` | 370 |
| `linux-build-inputs.json` | 218 |
| `macos-arm64-build-inputs.json` | 196 |
| `macos-arm64-build-info.json` | 187 |
| `SHA256SUMS-macos-arm64.txt` | 151 |
| `linux-x86_64-build-inputs.json` | 146 |
| `Project-Midas-ADS-windows-x86.zip` | 77 |
| **Every file** | **21,433** |

A download is one fetch of a file, as GitHub counts it: a new player, the game updating itself, a mirror or a bot all count the same. The browser build is not a download and is not counted.

GitHub keeps no history, so the days before 24 Dec 2026 are an estimate: each build's downloads, placed on the day the build was released. From that day on each night's total is the one counted that night.
