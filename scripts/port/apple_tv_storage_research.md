# tvOS persistent storage for player data (TV-003 Task 3)

Researched 2026-12-09, against the tvOS 27.2 SDK in this Mac's Xcode
(`AppleTVOS27.2.sdk`), Apple's current documentation, its archived guides
and Apple staff answers on the Developer Forums.

**Summary.** On a device, the only local store Apple documents as both
persistent and writable is `NSUserDefaults`. The SDK header puts numbers on
it: a warning at 512 KB and termination at 1 MB. Files go in
`Library/Caches` or `tmp`, which the system may purge while the app is not
running. Apple staff and a 2026 tvOS 26 report both show the sandbox
refusing writes to `Documents`, `Library` and `Application Support`.
Nothing in tvOS 17 to 27 changes this. Off the device, tvOS offers iCloud
key-value storage (1 MB, 1024 keys) and CloudKit. Both need a paid
membership and a provisioning profile. iCloud Documents, GameKit saved
games and the new GameSave framework are not offered on tvOS. The keychain
is persistent but isn't designed for bulk data.

Where this file says SDK, the path is relative to
`$(xcrun --sdk appletvos --show-sdk-path)/System/Library/Frameworks/`.

## 1. Local writable locations on a real Apple TV

**What Apple documents.**

- The archived *App Programming Guide for tvOS*, "Local Storage for Your App
  Is Limited" (footer "Updated: 2017-01-12"), says an app "can only access
  500 KB of persistent storage that is local to the device (using the
  `NSUserDefaults` class)". It says everything else "must be purgeable",
  and data in the cache directory "is not deleted while the app is running"
  but "may be deleted" when space is low and the app isn't running
  ([guide](https://developer.apple.com/library/archive/documentation/General/Conceptual/AppleTV_PG/index.html)).
- The guide's "iCloud Storage" page (same date) says "there is no guarantee
  that information stored on the device will be available the next time a
  user opens your app"
  ([iCloud Storage](https://developer.apple.com/library/archive/documentation/General/Conceptual/AppleTV_PG/iCloudStorage.html)).
- For all platforms, Apple names `tmp` and `Library/Caches` as the
  container's purgeable directories, which "the system periodically purges"
  ([Optimizing Your App's Data for iCloud Backup](https://developer.apple.com/documentation/foundation/optimizing-your-app-s-data-for-icloud-backup)).
- No current Apple page says which other container directories a tvOS app
  may write. No page has replaced the 2017 guide on this point.

**What Apple staff have said (forums).**

- 2015, tvOS 9 beta, Apple staff: "all local storage can be purged before
  the next time a user opens the app"
  ([thread 18465](https://developer.apple.com/forums/thread/18465)).
- 2015, Apple Technology Evangelist: "NSUserDefaults is allowed, and
  supports up to 500KB of data". Temp and cache data "will be purged". Purges
  usually happen "when rebooting the device or when the device is
  constrained for resources and your app isn't running". Also "the keychain
  is persistent". On persistence: NSUserDefaults lasts "as long as the user
  does not delete the app"
  ([thread 16967](https://developer.apple.com/forums/thread/16967)).
- 2017, tvOS 10.2/11, DTS (Quinn "The Eskimo!") reproduced on a real Apple
  TV a sandbox denial on creating a directory under `Library`
  (`deny(1) file-write-create .../Library/Testing123`, `EPERM`). He said
  "tvOS as a platform really wants folks to put data in specific
  locations". In 2018 he pointed a developer to `NSCachesDirectory` or the
  temporary directory, and noted keychain items live "in a system-wide
  database, not in your app's container"
  ([thread 89008](https://developer.apple.com/forums/thread/89008)).

**What developers have observed (secondary).**

- 2015: "Documents folder cannot be opened on the real Apple TV" (thread
  18465, a non-staff reply).
- September 2026, Apple TV 4K (3rd gen), tvOS 26.5/26.6: creating
  `Library/Application Support/<app>/` failed with Cocoa error 513
  (`NSFileWriteNoPermissionError`). The same files under `Library/Caches`
  worked ([a public project's issue](https://github.com/chrissotraidis/kartpad/issues/17)).
- Unity's documentation says `Application.persistentDataPath` "is not
  supported and returns an empty string" on tvOS
  ([Unity](https://docs.unity.com/en-us/engine/current/script-reference/unityengine/application/persistentdatapath)).

**App Group containers.** The API is available on tvOS
(`containerURLForSecurityApplicationGroupIdentifier:`, tvos(9.0), SDK
`Foundation.framework/Headers/NSFileManager.h:996`). The App Groups
capability is offered on tvOS even to free accounts
([tvOS capabilities](https://developer.apple.com/help/account/reference/supported-capabilities-tvos)).
Apple doesn't say whether a tvOS group container is writable outside
`Library/Caches`, or whether it gets purged. The iOS text says the system
"creates only the `Library/Caches` subdirectory automatically"
([doc](https://developer.apple.com/documentation/foundation/filemanager/containerurl(forsecurityapplicationgroupidentifier:))).
A 2015 forum question on this got no answer
([thread 21691](https://developer.apple.com/forums/thread/21691)).
**Unknown; needs a device probe.**

| Location | Writable on device | Purged | Evidence |
| --- | --- | --- | --- |
| `Documents` | No: write refused | n/a | Device probe, tvOS 27.2.1 (TV-004); 2015 and 2026 reports |
| `Library/Application Support` | No: folder creation refused | n/a | Device probe, tvOS 27.2.1 (TV-004); 2026 report (513) |
| `Library/Preferences` | Yes (own file written, read, deleted) | Not documented | Device probe, tvOS 27.2.1 (TV-004); the defaults' own folder, not a documented place for files |
| `Library` (other) | No (sandbox deny) | n/a | DTS reproduction, tvOS 11 (staff) |
| `Library/Caches` | Yes | When the app isn't running, under space pressure or at reboot | Device probe (TV-004); guide 2017; staff 2015/2018 |
| `tmp` | Yes | Yes | Device probe (TV-004); staff 2015/2018; backup doc |
| App Group container | Unknown | Unknown | API available; no tvOS statement |

**The device probe (TV-004 Task 4, 2026-12-10).** A scratch app signed
with the check identifier ran on an Apple TV 4K with tvOS 27.2.1. In each
folder it tried to create the folder, then write, read back and delete a
small file. `Documents` refused the write and `Library/Application Support`
refused the folder ("You don't have permission"); `Library/Preferences`,
`Library/Caches` and `tmp` took all four steps. Preferences is where the
system keeps the defaults' plist; Apple documents no other files there, and
whether it is purged is unknown, so the game does not build on it. The App
Group container was not probed. The same run found that an app with no
scene manifest never reaches `didFinishLaunching` on tvOS 27: the probe had
to run from `main()`. The game is not affected, since its SDL keeps a
scene manifest (TV-003).

**The store on the device (TV-004 Task 5, 2026-12-10).** The game's
store (`port/src/port_tvos_store.m`) brought its files back on the same
Apple TV after a purge at start and one while the app was in the
background (3 and 5 files, 2,619 bytes stored), and tvOS posted no size
warning.

**Changes since 2017.** The tvOS 26 and 27 release notes have no
storage, defaults or file-system entries. tvOS 27 adds only localized asset
packs for Background Assets
([tvOS 26](https://developer.apple.com/documentation/tvos-release-notes/tvos-26-release-notes),
[tvOS 27](https://developer.apple.com/documentation/tvos-release-notes/tvos-27-release-notes)).
I found no WWDC session or document that changes the model.

## 2. NSUserDefaults on tvOS

- **Limit and behaviour.** From the SDK header: "no limit for local user
  defaults except on tvOS, where a warning notification will be posted at
  512kB, and the process terminated at 1MB"
  (`Foundation.framework/Headers/NSUserDefaults.h:395`). The current
  documentation agrees. The system posts
  `NSUserDefaultsSizeLimitExceededNotification` on the main thread at 512 KB.
  "If your app continues to write ... the system terminates your app when
  the database reaches or exceeds 1 megabyte"
  ([doc](https://developer.apple.com/documentation/foundation/userdefaults/sizelimitexceedednotification)).
  So writes aren't refused: the app is killed. The archived guide's "500 KB"
  is the same budget, rounded.
- **What is measured.** Apple says "the size of your app's defaults
  database". It doesn't say whether that is the on-disk plist or the
  in-memory encoding, or whether keys count. **Unknown.**
- **Per app or per suite.** Not documented. Suites
  (`initWithSuiteName:`, `NSUserDefaults.h:166`) and App Group suites are
  separate domains on disk
  ([UserDefaults](https://developer.apple.com/documentation/foundation/userdefaults)).
  No Apple source says whether each domain gets its own 1 MB or whether
  they share one. Using a second suite to double the budget is
  **unverified**, and the termination makes a test risky.
- **Durability.** It survives cache purges. Per Apple staff it is lost when
  the app is deleted (thread 16967). I found no backup or migration path
  for Apple TV app data.
- **Multi-user (tvOS 13+).** With the User Management entitlement's "Runs
  as Current User" privilege, preferences, keychain, iCloud and Game Center
  are per Apple TV user. Without it the app runs as the default user
  ([Personalizing Your App for Each User](https://developer.apple.com/documentation/tvservices/personalizing-your-app-for-each-user-on-apple-tv),
  [entitlement](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.developer.user-management)).
  The tvOS capability table lists User Management for the paid program only.

## 3. NSUbiquitousKeyValueStore (iCloud key-value storage)

- **Availability.** tvos(9.0) (SDK
  `Foundation.framework/Headers/NSUbiquitousKeyValueStore.h:75`).
- **Limits** (header lines 61-74, and the
  [class page](https://developer.apple.com/documentation/foundation/nsubiquitouskeyvaluestore)):
  at most 1024 keys; 1 MB for all values; a single value can use the whole
  1 MB. Keys are at most 128 UTF-16 characters and don't count towards the
  quota. A write past a limit fails and leaves the store unchanged. A key
  that is too long raises an exception. Exceeding the quota posts
  `didChangeExternallyNotification` with
  `NSUbiquitousKeyValueStoreQuotaViolationChange`. The 2015 *iCloud Design
  Guide* gives the key limit as "64 bytes using UTF8 encoding"
  ([archived](https://developer.apple.com/library/archive/documentation/General/Conceptual/iCloudDesignGuide/Chapters/DesigningForKey-ValueDataIniCloud.html)).
  That conflicts with the current 128-UTF-16 figure. Plan for the smaller.
- **Entitlement.** `com.apple.developer.ubiquity-kvstore-identifier`,
  through the iCloud capability's "Key-value storage" service
  ([entitlement](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.developer.ubiquity-kvstore-identifier),
  [Configuring iCloud services](https://developer.apple.com/documentation/xcode/configuring-icloud-services)).
  The tvOS capability table marks it for the paid and Enterprise programs,
  **not** free accounts. A profile carrying the entitlement is therefore
  needed.
- **Distribution, with a conflict.** The class page and header (lines
  32-34) say "you must distribute your app through the App Store or Mac App
  Store". A 2018 non-staff forum answer reports that KVS works outside the
  App Store with a manually chosen profile. It cites WWDC 2016 for this
  ([thread 97922](https://developer.apple.com/forums/thread/97922),
  secondary). Development-signed device builds are the normal way to test
  iCloud. The App Store wording most likely excludes only builds with no
  profile, but Apple doesn't say so. **Verify on the device.**
- **No iCloud sign-in.** "If the device doesn't have an active Apple
  account, the changes remain only on the current device." After sign-in,
  the system "reconciles the values there with the local ones" (header
  lines 48-53). Apple doesn't say where that local copy lives, or whether
  tvOS can purge it. **Unknown.**
- **Sync and merge.** Sync is automatic, at times the system picks. When
  another device has written recently, the local write isn't uploaded.
  Instead, the app is notified to adopt the server values (iCloud Design
  Guide). Whole values replace each other; nothing merges at a finer grain.
  The app has to handle `NSUbiquitousKeyValueStoreAccountChange` and
  initial sync (header lines 142-148).
- **Self-signed simulator build.** Unverified. A self-signed build has no
  team, so it can't carry a valid team-prefixed identifier. A 2013 Apple
  mailing-list reply says that in the simulator, KVS data "is saved locally,
  but it's never synced"
  ([cocoa-dev](https://lists.apple.com/archives/cocoa-dev/2013/Jun/msg00006.html),
  old and secondary). Expect no sync without team signing.

## 4. CloudKit private database

- **Availability.** CloudKit is in the tvOS SDK and documented for tvOS
  9.0+ ([CloudKit](https://developer.apple.com/documentation/cloudkit)).
  `CKContainer` and `CKAsset` carry no tvOS-specific attribute, so they
  inherit tvOS availability from iOS (SDK
  `CloudKit.framework/Headers/CKContainer.h:65`, `CKAsset.h:25`). Only
  user-discovery calls are `API_UNAVAILABLE(tvos)` (`CKContainer.h:267`).
- **Quota.** Private records "are counted towards the owner's iCloud account
  storage quota" (`CKDatabase.h:34`). A full account returns
  `CKErrorQuotaExceeded` (`CKError.h:164-171`).
- **Size rules.** A record's data "must not exceed 1 MB. Assets don't count
  toward this limit" (`CKRecord.h:92`). Per request: about 400 items and
  2 MB, not counting assets (`CKError.h:176-184`). A 1 MB save set fits in
  one record of `CKAsset` fields, or one asset per file. Fetched assets land
  in a staging area "the system regularly deletes", so copy them out at once
  (`CKAsset.h:20`,
  [CKAsset](https://developer.apple.com/documentation/cloudkit/ckasset)).
- **Entitlement and setup.** You need the iCloud capability with the
  CloudKit service (`com.apple.developer.icloud-services`), a registered
  `iCloud.<reverse-DNS>` container (`icloud-container-identifiers`) and
  Push Notifications, which Xcode adds. Then you set up the schema in the
  CloudKit Console and deploy it to production before release
  ([Configuring iCloud services](https://developer.apple.com/documentation/xcode/configuring-icloud-services)).
  This needs a paid or Enterprise membership (tvOS capability table). Core
  Data's CloudKit guide says "You need an Apple Developer Program account"
  ([Mirroring a Core Data store](https://developer.apple.com/documentation/coredata/mirroring-a-core-data-store-with-cloudkit)).
- **Simulator.** "Simulator works only with the development environment"
  (`CKContainer.h:64`). That means a team-signed simulator build, not a
  self-signed one.
- **Offline, latency.** CloudKit "provides minimal offline caching support"
  and "relies on the presence of the network" (CloudKit overview). Without
  an account, private-database saves fail
  (`CKErrorNotAuthenticated`, `CKError.h:86`). Apple publishes no latency
  figure. Each save or fetch is a network round trip, and the server may
  rate-limit (`CKErrorRequestRateLimited`). The game still needs a local
  copy, which on tvOS means defaults or Caches.
- **Multi-user.** CloudKit notifications carry the subscription owner so a
  tvOS app can ignore other users' pushes (`CKNotification.h:106`).

## 5. iCloud Documents / ubiquity containers

- The SDK headers mark the APIs as available:
  `URLForUbiquityContainerIdentifier:` and `setUbiquitous:...` are tvos(9.0)
  (`Foundation.framework/Headers/NSFileManager.h:789,832`), as are
  `NSFileCoordinator` (`NSFileCoordinator.h:144`) and `NSMetadataQuery`. The
  entitlement pages list tvOS.
- But Apple's tvOS capability table has only "iCloud: CloudKit" and
  "iCloud: iCloud key-value storage". The iOS table also has "iCloud:
  iCloud documents"
  ([tvOS](https://developer.apple.com/help/account/reference/supported-capabilities-tvos),
  [iOS](https://developer.apple.com/help/account/reference/supported-capabilities-ios)).
  The archived tvOS guide names only KVS and CloudKit as storage options.
  The two frameworks built on iCloud Documents (GameKit saved games and
  GameSave, below) are unavailable on tvOS.
- **Conclusion:** the symbols compile, but the service can't be provisioned
  for a tvOS app. Treat it as unavailable. High confidence for provisioning.
  What the API returns at runtime on tvOS was not tested.

## 6. Game Center saved games

- **Not available on tvOS.** `GKSavedGame` is `API_UNAVAILABLE(tvos,
  watchos)`, and so are `fetchSavedGames...`, `saveGameData:withName:...`,
  delete and resolve (SDK `GameKit.framework/Headers/GKSavedGame.h:8,22-37`).
  The documentation lists iOS, iPadOS, Mac Catalyst, macOS and visionOS
  only ([GKSavedGame](https://developer.apple.com/documentation/gamekit/gksavedgame)).
- On other platforms it needs Game Center sign-in, an iCloud account with
  iCloud Drive turned on, and the iCloud Documents capability with a
  container
  ([Saving the player's game data](https://developer.apple.com/documentation/gamekit/saving-the-player-s-game-data-to-an-icloud-account)).
  Apple publishes no size limit for it.
- **GameSave** (new in 2025, the 26 releases) syncs save directories through
  iCloud Drive and needs iCloud Documents. It is documented for iOS,
  iPadOS, Mac Catalyst, macOS and visionOS 26
  ([GameSave](https://developer.apple.com/documentation/gamesave)).
  `GameSave.framework` is in this Xcode's iPhoneOS, MacOSX and XROS 27.2
  SDKs, but not in AppleTVOS 27.2.
- In May 2026 a DTS engineer confirmed that neither is on tvOS. He
  recommended using iCloud directly: "CloudKit will give you the exact same
  cross-device syncing behavior that the GameKit APIs provide under the
  hood" ([thread 826623](https://developer.apple.com/forums/thread/826623)).

## 7. On-Demand Resources and Background Assets

- **ODR.** `NSBundleResourceRequest` downloads "content hosted on the App
  Store", tagged at build time
  ([doc](https://developer.apple.com/documentation/foundation/nsbundleresourcerequest)).
  The app can't write into it. The tvOS 27 SDK deprecates it: "Use
  Background Assets instead", `tvos(9.0, 27.0)` (SDK
  `Foundation.framework/Headers/NSBundle.h:721`).
- **Background Assets.** tvOS 18.4+ for the download manager
  (`BackgroundAssets.framework/Headers/BADownloadManager.h:13`); tvOS 26 for
  managed asset packs (`BAAssetPackManager.h:19`). Asset packs are read
  through `contentsAtPath:` and `fileDescriptorForPath:`. Apple: "Use the
  Background Assets framework only to download additional assets for your
  app; don't use it for any other purposes"
  ([doc](https://developer.apple.com/documentation/backgroundassets)).
- **Confirmed:** both deliver read-only content and don't fit player data.

## 8. Anything newer

- **GameSave** (2025) is the only new save API, and it is not on tvOS (§6).
- **NSPersistentCloudKitContainer** is on tvOS 13+
  (`CoreData.framework/Headers/NSPersistentCloudKitContainer.h:46`), and
  SwiftData on tvOS 17+. Both keep a local SQLite store that mirrors the
  private database. `defaultDirectoryURL` is "platform-dependent", and the
  tvOS location isn't documented
  ([doc](https://developer.apple.com/documentation/coredata/nspersistentcontainer/defaultdirectoryurl())).
  Given §1, a tvOS store would have to sit in Caches with an explicit URL,
  and a purge then means a full re-download from CloudKit. It is CloudKit
  with a schema layer, not new local storage.
- `NSURLIsPurgeableKey` (tvos(14.0), SDK
  `Foundation.framework/Headers/NSURL.h:471`) only marks a file as one the
  system may remove. It doesn't make anything persistent.
- I found no WWDC 2023–2026 session or release note that changes tvOS local
  storage or purge behaviour. Nothing found.
- **Offline video, as streaming apps do on a phone, isn't on tvOS
  either** (asked 2026-12-09: can large files be kept the way Netflix keeps
  downloads?). Apple's download API for offline video,
  `AVAssetDownloadURLSession` and `AVAssetDownloadTask`, is marked
  `API_UNAVAILABLE(tvos)` (SDK `AVFoundation.framework/Headers/`
  `AVAssetDownloadTask.h:114` and `:346`). Netflix's Help Center lists
  downloads on phones, tablets and Chromebooks only, with no TV device
  ([help.netflix.com/en/node/54816](https://help.netflix.com/en/node/54816);
  secondary to the question of what tvOS allows, but first-party for
  Netflix). Streaming apps on Apple TV buffer in memory or in
  `Library/Caches`, which the system may purge; that's the cache the game
  already uses for its root, not a way to keep a save.

## 9. Practical comparison

"Dev device" means a development-signed build on an Apple TV with a paid
account. Capacities are Apple's figures, set against this game's 6 KB now,
420 KB realistic and 950 KB worst case.

| Option | Capacity | Survives purge / reinstall / device change | Entitlement, paid account | User sign-in | Self-signed sim | Dev device | TestFlight / App Store | Code cost (ObjC/C) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| NSUserDefaults | Warn 512 KB, killed at 1 MB | Yes / no / no | None | No | Yes | Yes | Yes | Low (planned bridge) |
| Files in `Library/Caches` | Disk space | No / no / no | None | No | Yes (proves nothing) | Yes | Yes | None |
| `tmp` | Disk space | No / no / no | None | No | Yes | Yes | Yes | None |
| `Documents`, `Application Support`, `Library` | n/a | n/a | n/a | n/a | Writes succeed | Refused (probed, TV-004) | Refused (reported) | n/a |
| App Group container | Unknown | Unknown | App Groups (free accounts too) | No | Likely | Unknown | Unknown | Low |
| Keychain | Not documented | Yes (staff 2015) / not documented / no | None for own items | No | Fragile without app-identifier | Yes | Yes | Moderate; not designed for bulk data |
| iCloud KVS | 1 MB, 1024 keys | Yes / yes / yes (same Apple account) | KVS entitlement; paid | For sync only; local otherwise | Unverified; no sync | Expected yes; docs say App Store | Yes | Low–moderate: merge on external change, quota and account notifications |
| CloudKit private DB | User's iCloud quota; 1 MB a record plus assets | Yes / yes / yes | CloudKit container; paid | Yes (iCloud) | No (team-signed dev env only) | Yes (dev env) | Yes (prod env, schema deployed) | High: async operations, account status, conflicts, assets, local copy |
| Core Data + CloudKit | As CloudKit | Cloud copy yes; local store purgeable | As CloudKit | Yes | No | Yes | Yes | High; ill-suited to flat files |
| iCloud Documents | n/a | n/a | Not offered for tvOS | n/a | No | No | No | n/a |
| GameKit saved games / GameSave | n/a | n/a | Unavailable on tvOS | n/a | No | No | No | n/a |
| ODR / Background Assets | Read-only | n/a | n/a | n/a | n/a | n/a | n/a | Not applicable |

The keychain row rests on a 2015 staff answer and Quinn's 2018 remark. I
found no Apple size limit and no tvOS statement on app deletion. Using it
for hundreds of KB of game data is outside its intended use and untested.

## 10. Common practice (secondary evidence)

- **Unity:** on tvOS `Application.persistentDataPath` returns an empty string
  (Unity docs, §1). On Apple platforms PlayerPrefs uses `[NSUserDefaults
  standardUserDefaults]`
  ([PlayerPrefs](https://docs.unity.com/en-us/engine/current/script-reference/unityengine/playerprefs)).
  So Unity tvOS games default to defaults-backed prefs, and anything larger
  is left to the developer.
- **Unreal Engine:** community threads describe the engine's optional
  CloudKit save sync for iOS and tvOS. One reports that a tvOS game "is not
  able to save a Savegame file to a local slot like iOS can"
  ([Unreal forums](https://forums.unrealengine.com/t/cloudkit-for-ios-and-tvos-implementation-for-blueprint-only-projects/142729),
  unverified user reports).
- **Apple's own advice to game developers** (2015 forums, 2017 guide, 2026
  DTS): use defaults for small local data, KVS under 1 MB, and CloudKit
  above that.
- I found no first-party write-up naming a shipped tvOS game's storage
  design. Treat "defaults plus KVS or CloudKit" as the documented pattern,
  not an observed survey.

## What this means for TV-003

The evidence doesn't change the premise of the current plan. On a device,
`NSUserDefaults` is the only documented persistent local store, and the
game's root has to sit in `Library/Caches`. It does put numbers on the
risk: past 512 KB the app gets a warning, and at 1 MB it is killed. The
950 KB worst case is therefore close to fatal if mirrored raw.

**(a) Simulator / ad-hoc build now.** The simulator writes anywhere and
can't use iCloud without team signing. The options it can exercise:

1. **Defaults mirror with the 400 KB cap, as planned.** It stays under the
   warning. The trade-off: realistic data (420 KB) already slightly exceeds
   the cap, so some files need a priority order (settings and EEPROM
   first, records last) or a policy for what to drop.
2. **Defaults mirror with compressed values** (zlib or Apple's Compression
   framework, stored as `NSData`). This is text, so it should fit 950 KB well
   under 512 KB, though the ratio here is unmeasured. It costs a little code,
   and the stored values stop being human-readable.
3. **Listen for the size notification.** Observe
   `NSUserDefaultsSizeLimitExceededNotification` as a tripwire under either
   option. Note that the simulator may never post it.

**(b) Device (development-signed) or App Store build.**

1. **Defaults only (1 or 2 above).** Needs no account and no sign-in, and
   works offline. Data is lost when the app is deleted and doesn't follow
   the player to another Apple TV. With "Runs as Current User" (paid
   program), data is per Apple TV user.
2. **Defaults plus an iCloud KVS mirror.** Survives deletion and device
   change, and works offline: it stays local until sign-in. The 1 MB total
   holds the realistic set raw, and the worst case only compressed. Needs
   the paid account, the KVS entitlement in the profile, and a rule for
   adopting server values on external change. The class page's App Store
   wording should be checked on the device.
3. **Defaults plus CloudKit private database** (files as `CKAsset`s). No
   practical size ceiling, and it counts against the player's iCloud
   storage. It needs network and an iCloud account, a container with a
   deployed schema, and the most code. It still needs a local copy, which on
   tvOS means defaults or Caches.
4. **Unproven local extras, for a device probe only:** writes into an App
   Group container (and whether they survive a purge), and a second defaults
   suite (whether it has its own 1 MB). Neither is documented. Don't build on
   either until a device run shows it works. A run that oversteps the defaults
   limit gets the app killed.

Options that the evidence rules out on tvOS: files outside Caches/tmp as
persistent storage, iCloud Documents, GameKit saved games, GameSave, ODR
and Background Assets.
