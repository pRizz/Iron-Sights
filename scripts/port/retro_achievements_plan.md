# RetroAchievements plan

Iron Sights will let a player log in to RetroAchievements (RA) once and earn
the existing GoldenEye 007 set's achievements while playing, in casual mode.
A player asked for it in
[issue 19](https://github.com/pRizz/Iron-Sights/issues/19) after RA opened
to recompilations and decompilation ports. The owner accepted this plan on
2026-12-20 with the two decisions below. Acceptance is not evidence that any
milestone works; the [milestone status](#milestone-status) records what has
been built and verified.

## Why, and on what terms

RA's page for ports
(<https://docs.retroachievements.org/general/recomps-and-decomps>, read
2026-12-20) allows a decompilation port to use an existing set with no
approval, on these terms:

- **Casual mode only.** `rc_client_set_hardcore_enabled(client, 0)` right
  after `rc_client_create`, and never 1. No hardcore unlocks and no
  leaderboard entries. RA says hardcore for ports has no date and may never
  come.
- **The original game's set as it is.** A port gets no set of its own.
- **One stable, unique User-Agent on every request**, in the form
  `ClientName/1.0.0 (OSName) key/value`: no `/` in the client name, a
  numeric version that only grows (a `-g<commit>` suffix is allowed), the
  parentheses for the operating system only. An HTTP library's default
  string, or another client's, is refused. An unregistered string shows an
  "Unknown Emulator" warning achievement until RAdmin is sent the string by
  on-site message.
- **Store the username and the login token, never the password.**
- **Never hardcode a game id, and never re-implement or hardcode trigger
  logic.** The game is identified by the RA hash of the player's ROM, and
  the server's set is evaluated by rcheevos.
- **A decompilation answers the set's reads of console RAM addresses from
  its native variables**, in the `read_memory` callback.
- Port-specific achievement faults go to this project's issue tracker, not
  to RA tickets.

## The main work

The set's logic reads N64 RAM by address. This port has no N64 RAM image:

- Globals are host globals in the executable's own sections.
- The heap is a 64 MB host arena (`portGetMempArena`, `port/src/pcsched.c`;
  banks carved in `src/memp.c`), and game pointers are host pointers.
- Data is little-endian. ROM data is swapped to host order as it loads.
- No file maps a symbol to its N64 address. About 1,200 comments in `src/`
  do (`//D:8004xxxx`, `//CODE.bss:800xxxxx`), for example `g_CurrentPlayer`
  at `0x8007A0B0` (`src/game/player.c`) and `g_CheatActivated` at
  `0x800696A0` (`src/game/front.c`). Many symbols have none.
- On the 32-bit builds a record's field offsets match the ROM's (`struct
  player`, `src/game/bondview.h`, is 0x2A80 bytes on the US build). On the
  64-bit builds every pointer and display list command grows, so they do
  not.

RA sees N64 RAM as emulators hold it: 32-bit words in the host's byte order
(rcheevos issue 302; N64Recomp's `recomp.h` holds it the same way). For an
RA address A:

| The set reads | True N64 address |
|---|---|
| 8 bits, a bit or a nibble at A | `0x80000000 \| (A ^ 3)` |
| 16 bits at an even A | `0x80000000 \| (A ^ 2)` |
| 32 bits or a float at A | `0x80000000 \| A` |

rcheevos' N64 map is three regions of System RAM, RA addresses
`0x000000-0x7FFFFF` for real addresses from `0x80000000`.

How much of the set can be answered is not known until the addresses it
reads are seen, so RA-002 is a study that stops for the owner's decision
before any menu or pop-up is built. The set had 141 achievements when this
was written (a search snippet, not the game page, which sits behind a bot
check).

## Owner's decisions (2026-12-20)

1. **Fair play: block cheat-like features only.** Achievements stay active
   with ADS, sprint, leaning, Suspend Points and the original game's cheat
   menu, as on an emulator in casual mode. They pause, with a notice that
   says why, while any of these is on: No Clip (`allow_noclip`), Unlock All
   (`unlock_all`), Enemy Boxes and Enemy X-Ray (`enemy_boxes`,
   `enemy_xray`), Explosive Rounds (`explosive_rounds`), Ludicrous Sprint
   (`ludicrous_sprint`), or a debug switch that changes play (`GE_CHEATS`,
   `GE_INVIS`, `GE_SPAWNXYZ`, `GE_SPAWNWEAPON`, `GE_GOTO`, `GE_SEED`,
   `GE_NOAIGOV`, `GE_FORCEROOM`, `GE_ALLROOMS` and their like). RA-003 fixes
   the exact list in one function: `portRaFairPlay` and the switch list in
   `port/src/port_ra_fairplay.c` (33 switches;
   [FORK-136](../../fork_changes/FORK-136.md) names them). Explosive
   Rounds pauses at Explosive and not at Visual, which only draws.
   **Added 2026-12-23, after RA-X64:** Reinforcements (`reinforcements`)
   above Original pauses too, as set or in a mission loaded with it. It
   sends guards the mission does not have, and such a mission numbers its
   props differently, which three achievements read by number.
   **Added 2026-12-23, after FORK-141:** a setting that makes a mission
   easier than the original beyond those allowed pauses too: ADS Aim Assist
   (`ads_aim_assist`) at Aimbot, and Reload Speed (`reload_speed`), Ammo
   Capacity (`ammo_capacity`) and Ammo Pickups (`ammo_pickups`) above
   Original, as does Damage Cooldown (FORK-143); Allow Noclip, the two
   ammo settings and Damage Cooldown until the next mission
   (`port/src/port_ra_hold.c`). One that makes it harder never pauses.
   `scripts/port/ra_fairplay_reviewed.txt` has the decision for every
   setting, and `ra_fairplay.py` fails on a new one without it.
2. **Desktop first.** Windows x86 and x64, Linux and Steam Deck. The
   browser, macOS and Apple TV are later milestones.
   **Changed by the owner on 2026-12-23:** macOS and Apple TV come before
   the release, not after it, and so does a run of the 64-bit Windows and
   Linux builds, which had only been compiled with the switch on. They are
   the milestones RA-X64, RA-MAC and RA-TV, and RA-005 follows them. The
   browser build is not supported for now (decision 3).
3. **No achievements in the browser build, for now** (2026-12-23). A page
   on another site cannot read RetroAchievements' answers: a session sent
   `dorequest.php` one request that needs no login, with another site's
   origin, and the answer came without the header a browser needs to hand
   it to the page (`Access-Control-Allow-Origin`), while the pre-check a
   browser sends first (`OPTIONS`) was refused with 422. That was one
   probe from one machine. The ways through are RetroAchievements
   allowing the game's site, which is theirs to grant, or a relay of the
   fork's own, which would carry every player's login token and is
   refused here. A browser may also not let a page set the User-Agent
   that RA knows a client by. The owner may reopen this; nothing is built
   for it until then, and the build switch goes on refusing a browser
   tree.

## Goals

- Log in once inside the game. Later starts log in with the stored token.
- The set is the server's, evaluated by rcheevos' `rc_client`. Nothing about
  an achievement is compiled into the game.
- An achievement the port cannot answer shows as Unsupported and never
  unlocks by mistake: a read of an address the map does not cover fails, and
  is never answered with zeros. Two exceptions (owner decisions,
  2026-12-21): a member of a record that the console has at a fixed address
  in one level reads 0 in the others, where the console holds something
  unrelated; without it 14 achievements could never be supported. And one
  byte of the console's main thread stack, which holds what a texture
  decode left there and no state of the game, reads 0 until a level has
  been loaded and 1 after; without it 3 could never be.
- Pop-ups for an unlock, progress, a challenge, the login summary,
  completion, a server error and a fair-play pause, over menus and play.
- A page listing the achievements with their state.
- Every new screen and row works with keyboard, mouse and gamepad (and
  browser touch when the browser milestone comes).
- Nothing reaches the network until the player logs in.

## Non-goals

- Hardcore mode, leaderboards and anything RA reserves for hardcore.
- A set of this port's own, or achievements for fork features.
- Offline unlocks kept across restarts. rcheevos retries a failed unlock
  while the game runs; one still pending at exit is lost.

## Anti-goals

- Never store, log or send anywhere but RA the player's password. Never
  write the token to a log, a crash report, a save export or `midas.ini`.
- Never copy RA's trigger logic or code-note text into the repository, a
  test or a committed report. The memory map names decomp symbols.
- Never start the client in a harness run (`GE_BENCH*`, `GE_INPUTPLAY`,
  `GE_FRAMES`, the audits), a comparison build (`GE_COMPARE`), Pose Lab or
  an oracle build.
- Never enable hardcore, and never offer the option.
- Never fetch, decode or upload anything during play that could have been
  done while loading.

## Design

New fork files, flat under `port/src` and `port/include` as the rest of the
fork is, with small hooks in upstream-owned files. Rules are pure functions
with ROM-free tests; the shell around them is thin.

| Piece | Files | Notes |
|---|---|---|
| rcheevos, a pinned release from its `master` branch (MIT) | `port/third_party/rcheevos/` and its `VENDORED.md` | Vendored by hand, as puff and picojson are. A directory exception in `.bright-builds-rules-checks.tsv`; its licence in `tools/THIRD_PARTY_NOTICES.txt` and the packagers' lists (`package_windows.py`, `package_linux.py`). Disc, zip and encrypted hashing compiled out. |
| Build switch | `GE_RETROACHIEVEMENTS` in `CMakeLists.txt` | Off unless a tree asks for it. The release trees ask since RA-005 (2026-12-26): Windows x86 and x64 (the `build_win` and `build_win64` lines of `.github/workflows/windows-release.yml`), Linux i686 and x86_64 (`linux_build.py`) and macOS (`macos_build.py`); the Apple TV build has asked since RA-TV (`tvos_update.py`). Refused for a browser, Xbox, comparison or lab tree. `worktree_build.py` builds a worktree as the releases are, with it; `--define GE_RETROACHIEVEMENTS=OFF` builds one without. |
| rcheevos' prefix | `port/src/port_ra_rcheevos_prefix.h` | Read ahead of every rcheevos file (`-include`), so the vendored files stay unmodified: its `isalpha`, `isdigit` and `isspace` are the C locale's and never the game's own (`src/str.c`), and on Windows its clock is `QueryPerformanceCounter`, not `clock_gettime` from a library the game does not link. |
| Test switch | `GE_RA_TEST` in `CMakeLists.txt`; `scripts/port/ra_stub_server.py` | A test build sends its requests to `GE_RA_TEST_HOST` when that is an address on 127.0.0.1, starts the client in a hidden run, and types `MIDAS_RA_TEST_PASSWORD` through the console's keys when `ra login` is waiting, so the stand-in run covers the password line. No release is configured with it and the Windows, Linux and macOS packagers refuse a tree that is. |
| Study switch | `GE_RA_STUDY` in `CMakeLists.txt`; `port/src/port_ra_study.c` | RA-002. Adds to `ra report` every reference the set shares, with its size and pointer chain, and each achievement's references, read from rcheevos' internal records. Compiled as rcheevos is, apart from the game's files; the client never depends on those records. No release is configured with it. |
| Rules | `port/src/port_ra_core.c`, `port/include/port_ra_core.h` | Pure: the User-Agent's form, a valid username and token, the login file's text, and whether a run is a player's (none of the harness variables set). |
| Memory view | `port/src/port_ra_memory.c`, `port/include/port_ra_memory.h` | Pure. A map is regions in address order, each a list of fields: values in the host's byte order, a member of every record of an array as a column, a host pointer read as the N64 address of the record it points at, or a word worked out from a record. A read is answered whole or not at all. A byte the map lacks fails the read: rcheevos then marks the achievements that read that fixed address Unsupported, and takes a read made through a pointer as 0. A record may be at one of several places in its region (the first player's, which follows each level's room memory), and a region says what a record that is not there reads as: a failed read, the default, or 0 for its members (`PORT_RA_ABSENT_ZERO`, which only the rows of the console's level memory use). |
| Memory map | `port/src/port_ra_memmap_us.c` | Rows of N64 address and the decomp's name for what is there, from the sources' address comments or, where there is none, from declaration and link order checked against the ROM's initial data. A member is named (`offsetof`, `sizeof`), so the 64-bit builds work; on a 32-bit build static assertions hold each member's offset to its N64 offset. A heap record the set reaches through a pointer has a stand-in N64 address in the expansion memory, which the game never uses. The console's own low memory (its exception vectors and the code the ROM starts with) is answered from the player's ROM, since a set reads it when a pointer it follows is null. The console's level memory is worked out from where its bss ends (`0x8008E360`) and each level's sizes: the first player's record is also at the address the level's `-ma` gives, and ten object records of Silo, Streets, Control and Bunker 2 are at the address the console loads their file at ([FORK-136](../../fork_changes/FORK-136.md) has the sums). The alarm sound's pointer, whose record has no N64 address, reads as a stand-in address in the console's sound memory while it is set. One byte of the console's main thread stack, where the console holds what a texture decode left, reads 0 until a level has been loaded and 1 after (owner decision, 2026-12-21). |
| Client | `port/src/port_ra_client.c`, `port/include/port_ra.h` | `rc_client`'s life, login by token, the game loaded by the ROM's RA hash (the MD5 of the image in z64 order, taken by `portRaRomLoaded` as `romdata.c` accepts the image, before any of it is converted in place), the event handler and `portRaFrame`, which idles the client when given no fields. Every `rc_client` call is on the game thread. The client is made only when a login is stored or the player logs in. |
| Console login (until RA-004) | `ra` in the tilde console (`port/src/port_console.c`) | `ra login <username>` asks for the password on a line the console never draws, prints, logs or keeps in its history (`portConAskSecret`); `ra logout`; `ra status`; `ra report` (RA-002) writes what the loaded set read and got no answer to. Keyboard only, which is why the switch stays off in releases until RA-004 gives every input a way. The console cannot type a backtick or a tilde (they close it) or a line over 120 characters. |
| HTTP | `port/fast3d/enhanced_fonts_http.cpp` gains a request with a POST body and a User-Agent; new `port/src/port_http_async.cpp` | The transports are GET-only today, and nothing hands a body back to a callback. One shared helper: a worker thread a request, and a pump the game loop calls directly that hands finished requests to their callbacks. The browser build's pause rule will need the same shape. Existing callers do not change. |
| Fair play | `port/src/port_ra_fairplay.c` | Pure: from the settings and switches to "active" or the reason for the pause, with the names and the notice's two lines. |
| Play | `port/src/port_ra_play.c`, `port/src/port_ra_game.c` | RA-003. `port_ra_play.c`, beside rcheevos and without the game's headers: the set's logic each tick and what it costs, the pause, rcheevos' events as pop-ups, and a Suspend Point's copy of the set's progress. `port_ra_game.c` is the game's side (`port/include/port_ra_game.h`): the settings fair play reads, the clock, the mission, the sound and the drawing; a harness stands in for it. **While paused the client is in spectator mode, which sends nothing, and the set's logic is not run at all**; when the pause ends the set's progress is reset. As first written the plan had the logic running in spectator mode, which marks what is met as earned for the session without sending it. A debug switch, and a study build's report run, set spectator mode before the set is asked for: rcheevos then starts no session. |
| Login store | `port/src/port_ra_login.c` | `Data/RetroAchievements/login.ini` under `portRootPath()`: the username and token. Outside `midas.ini`, so Reset Settings never touches it. |
| Pop-ups | `port/src/port_ra_toast.c` | Pure: what is on screen at a given millisecond (one pop-up at a time from a queue, the progress line, a mark for each challenge shown in the mission being played, and the cards the Achievement Challenges control opens them into), and a description's lines. `port/src/port_ra_levels.c`, pure, reads the mission and the difficulty a challenge's description names. `portRaToastRender` in `port_ra_game.c` draws it where `portStateRender` is called (`src/boss.c`), the last thing on every screen but the console, with `portHudPanel` and `portHudLabel` (`port/src/port_hud.c`). The sound is one of the ROM's, a key's pickup chime (the lift's bell until the owner chose the chime, 2026-12-21), through `sndPlaySfx`: the port has no path for a sound that is not from the ROM. It rings as a pop-up comes up, so achievements earned in one frame ring one after another. |
| Pages | `port/src/port_ra_pages.c`, `port/src/port_ra_menu.c` | A fork page, **Achievements**, built as an Iron Sights subsection and moved on 2026-12-23 (owner decision) to the Options folder's own list (the row after Iron Sights, above the Get rows) and, on the watch, to the last page of Gameplay: the account (log in, log out), pop-ups, sound and the list. Rows follow the trace of a recent setting (Ammo Pickups, FORK-135): `port_options.c`, `front.c`, `port_watchpages.c`, `port_option_help.c`, `tools/midas_ini_help.txt`, `port_settings_reset.c`, `settings_placement.py`. **As built (RA-004):** `port_ra_pages.c` is pure, the account's and the list's text laid out in lines for either menu; `port_ra_menu.c` fills it from `rc_client`. Three settings: Achievement Pop-ups (All, Unlocks Only, Off), Challenge Marks and Unlock Sound. The folder's list is an index of groups (Earned, Challenges Under Way, Almost There, each mission, General, Cannot Be Earned Here), each on a page of its own with badges two rows high, since the owner's first look found the earned at the end of one list of about 35 screens; the watch's is the mission being played, as text. A row, View on RetroAchievements, opens the loaded game's page on the site in the system's browser (`port_ra_site.c`), by the number the loaded set gives, never one written in the game; an Apple TV has no such row. On a group's page in the folder an achievement's title opens that achievement's page the same way (added after RA-004 closed, 2026-12-23); the watch's list has no such links. The watch's Account page shows the state and logs out, and does not log in: the watch has no keyboard. |
| Password entry | the on-screen keyboard in `src/game/front.c` (`portOskOpen`) | It holds 21 characters of A-Z, 0-9 and four marks, unmasked. A password needs a masked mode, more length and every printable ASCII character, by keyboard, gamepad and, later, touch. **As built (RA-004):** `portOskOpenExt`, for a login only: 127 characters, a SYM button for the 32 marks and CAPS for small letters, the keys in the frontend font (the small one has no lower case), a field of stars with the character last picked from the grid plain for a second, and a name in the title's place for the four keys the fonts draw like another. Touch waits for the browser build. |
| Badges | `port/src/port_ra_badges.c`, `port_ra_badge_rules.c`, `port_ra_badge_png.cpp`, `port_ra_badge_draw.c` | RA-004. One picture an achievement, fetched over https when a set has loaded, four at a time, and kept in `Data/RetroAchievements/Badges`; decoded by the fonts' PNG decoder to 64 by 64 and stored only in the menus and a stage's warm-up frames, where each badge the mission can show is drawn once, so play never reads, decodes or uploads one. Drawn as two halves, since one texture load holds 4 KB: 4 triangles and 2 draw calls a badge on screen. |

Hooks:

- `src/boss.c`, after `lvlTick()`: `portRaFrame(g_ClockTimer)` runs
  `rc_client_do_frame` once for each 60 Hz field the tick covered, so a
  trigger that counts frames keeps an emulator's timing at any tick rate.
  While the simulation is held it calls `rc_client_idle`.
- `port/src/romdata.c`, where the image is accepted: `portRaRomLoaded`.
- `port/src/port_console.c`: the `ra` command and the secret line.
- `src/boss.c`, beside `portStateRender`: the pop-ups.
- `port/src/port_state.c`: a Suspend Point that is saved writes the
  set's progress beside it (`<the point's file>.ra`,
  `rc_client_serialize_progress_sized`), and one that is loaded restores
  it when the point has it, and resets it otherwise
  (`rc_client_deserialize_progress_sized`).

## Constraints

- **Load before play.** Login, the set and the badges are fetched at boot or
  from the menu, on worker threads. A badge that is not ready is left out of
  its pop-up. `late_load_audit.py` must show no new late load.
- **Per-frame cost.** `rc_client_do_frame` is game-thread work, not
  drawing; RA-003 times it once in a profiled smoke run and records the
  figure. (As built: a smoke route is a harness run, which never has a
  client, so the client counts the host clock around its own frames and
  a study build's report run gives the figure from a mission: 84
  microseconds a frame with the real set, in FORK-136.) A pop-up is a
  fixed number of triangles through an existing path:
  its entry gives the triangles and draw calls, and it needs no benchmark.
- **64-bit builds.** rcheevos and the new files compile at
  `GE_POINTER_BITS=64` with no new warning class. The memory map never
  reads a record through another type without its reviewed line.
- **Settings placement, reset and input idioms** as `AGENTS.md` has them.
- **Privacy.** A request carries the player's RA username and token, which
  they gave for this, and nothing else of theirs.
- **Browser pause rule** (not supported for now, decision 3; kept for the
  day it is). `rc_client`'s `server_call` is
  called through a pointer, so it only starts a request and returns; the
  pump hands the answer back from a direct call.

## Milestones

Each lands on `main` with its checks, its inventory entry and this file's
status table brought up to date.

**RA-000 - Plan.** This file, its line in `AGENTS.md` and the inventory
entry (FORK-136).

**RA-001 - Client skeleton.** rcheevos vendored; the build switch; the POST
request and the async pump; the login store; a masked, keyboard-only login;
hardcore off; the User-Agent; the game loaded by its hash; the session
logged. Tests against a stub server. It reads no game memory: every read
fails, so an achievement that reads memory is Unsupported and none of a
real set can unlock.

**RA-002 - Memory study (gate).** The memory view and a first map from the
decomp's address comments. The owner logs in and types `ra report` in the
console, which writes the achievements supported and unsupported and every
address the map does not cover to `Data/RetroAchievements/coverage.txt`;
the report stays local. `scripts/port/ra_coverage.py` runs the same in a
hidden study build with the stored login, the one exception to the rule
that a hidden run never starts the client (owner decision, 2026-12-20).
Addresses for the symbols without a comment come from each file's
declaration order and the link order, checked against the ROM's initial
data; the tree has no N64 toolchain to build a map with. **Stop and show the
owner the coverage**: the owner decides whether partial coverage ships.

**RA-003 - Play.** The frame cadence, the fair-play pause, Suspend Points,
pop-ups and sound, rich presence.

**RA-004 - Menus.** The Achievements subsection, the account page with the
extended on-screen keyboard on every input, the achievement list, and
badges, fetched and cached while loading.

The next three come before the release (owner decision, 2026-12-23). Each
is named for its platform, so that RA-005 stays the release's name where
`AGENTS.md`, `CMakeLists.txt` and the sources already use it.

**RA-X64 - 64-bit Windows and Linux.** Both have only been compiled with
the switch on. The Windows x64 game is built and run: the study report
reads the real set, and what the memory map answers is compared with the
32-bit build's in the same states of the same levels, over addresses of
every region of the map. The Linux game is built with the switch on and
its harnesses and the stand-in server run pass there, which is the first
use of its request code for a POST. It also leaves the owner a play-test
list of the rows no one has earned in play, and says which fork settings
move the prop and guard slots that 13 achievements read by number (5, as
it found).

**RA-MAC - macOS.** The request code is Linux's, POST included, and the
map is the 64-bit one RA-X64 checks. The build switch stops refusing a
macOS tree and goes on refusing an Apple TV one; CI's macOS job compiles
it and runs the harnesses; the game is run on a Mac, logged in and played
by the owner. **As designed with the owner (2026-12-23):** nothing new is
written for the Mac. The login file needs no code of its own: the game
makes `Data/RetroAchievements` under its root, which for a bundled game
is `~/Library/Application Support/Iron Sights` (`portInitRootDir`), so
`port/src/port_macos_data.c`, which this line first named, is unchanged.
The token stays in that file, the owner's alone to read, as on Linux,
and not in the Keychain. `ra_stub_server.py` and `ra_coverage.py` follow
the Mac's run rules (hidden, out of the Dock, a home and an icon cache of
their own). CI's existing macOS video tree is configured with the switch
on, with no tree added, and the release tree stays without it until
RA-005. The Mac package with the switch on and its licences are RA-005's.

**RA-TV - Apple TV.** Its request code (`port/src/port_tvos_http.m`) only
downloads and sends a fixed User-Agent: it gains a POST and the client's
User-Agent. The login file joins `port_tvos_store.m`'s list. The login
keyboard and the pages are driven by a remote and a controller; a row
that opens a browser has nothing to open there. The build switch stops
refusing a tvOS tree. It reaches only the builder's own install, as every
Apple TV build does.

Designed with the owner on 2026-12-24, from a reading of the code at
`main` 94e21165. One way was sensible: fill the Apple TV's gaps behind
the interfaces the other builds use. The system's keyboard was refused
(the game takes the remote's presses, the note at `PORT_OSK_ROWS`), and
so were a paired keyboard's typing and paste.

- **Requests.** `port_tvos_http.m` gains a request form beside its
  download: a GET or a POST with the caller's User-Agent and content
  type, the server's status, the body of an answer of any status, and a
  30 s limit on the whole request as libcurl's has. The download keeps
  dropping an error page. `platform_request_transport`
  (`port/fast3d/enhanced_fonts_http.cpp`) returns it on tvOS.
- **The login file** `Data/RetroAchievements/login.ini` joins the
  store's list whether or not the client is built, so a build without
  the switch keeps a stored login. It is written back with mode 600 in
  a folder of mode 700, stored as soon as it is saved, and taken out of
  the store as soon as a logout removes it, so that a game ended just
  after a logout does not come back logged in.
- **Badge pictures** stay in the caches folder and are fetched again
  after tvOS empties it: the set's 161 are 1.03 MB on the Mac, the store
  holds 400 KB and tvOS ends an app at 1 MB of preferences.
- **The client** names its system `tvOS`, and on tvOS alone is given a
  clock of real time: rcheevos falls back to `clock()`, the processor's
  time, for an Apple target that is not a Mac, which would slow its
  pings and timers.
- **Rows.** View on RetroAchievements is already left out of both menus
  on tvOS. The login keyboard's symbols and masked field have never
  been compiled there; they are walked with the remote and a controller.
- **Builds.** The switch takes a tvOS tree with picture; CI's two tvOS
  video trees get it, with no tree added. `ra_stub_server.py` runs the
  game in the tvOS simulator.
- **The scheduled update** (`tvos_update.py`) builds without the switch
  until the owner marks RA-TV done, and with it from then on (owner
  decision, 2026-12-24): it reaches only the owner's Apple TV. Until
  then a scheduled run replaces a hand-installed build that has the
  client; the stored login stays. The owner marked RA-TV done that
  day and the job's configure line has the switch; the job runs its
  checkout's copy of the tool, so it builds with the switch from the
  second install after that change.
- **The owner's part,** on the Apple TV, each install asked for first
  since it wakes the television: a login with the remote, an
  achievement earned, a relaunch that logs in by the token, a logout.

**RA-005 - Release.** The owner sends the User-Agent to RAdmin; licences in
the packages; `README.md` and `START-HERE.txt`; the switch on in CI for
each platform whose milestone above is done; the `WHATS_NEW.md` line; an
answer on the issue.

**Not planned.** The browser build (decision 3). Should it be reopened:
RetroAchievements' word that the game's site may call its server comes
first, then requests through the pump (`web_asyncify.py`), a place for
the login in the browser's storage, and a login by touch.

## The owner's part

- An RA account, and logging in inside the game. A session never types the
  owner's password.
- Reading the set's code notes on RA's site when a symbol needs naming.
  Open from RA-002: what the byte at `0x030AC6` means (it is one byte of
  `ptr_alarm_sfx`, a pointer to a sound record, which has no N64 address
  here; two achievements read it), and what the byte at `0x3AE8B1` means
  (it is a byte of the console's main thread stack; three read it). Both
  were read on 2026-12-21, in the owner's browser: the first is in the
  map, and the second is answered with a value that stands for it (owner
  decision, 2026-12-21). The other 25 of the set's 26 fixed heap
  addresses are named (the heap study, 2026-12-21).
- The message to RAdmin with the final User-Agent (RA-005). Sent on
  2026-12-26; their reply is awaited.
- A Mac and an Apple TV for RA-MAC and RA-TV: the runs, the login and the
  play-test there. A session on the Windows machine can only have those
  builds compiled by CI.

## Verification

- ROM-free, at every width `harness_widths.sh` offers and named in a
  workflow: `test_ra_memory.sh` (8-, 16- and 32-bit reads, stand-in
  pointers, a failed read for an unmapped byte) and `test_ra_client.sh`
  (`rc_client` against a fake server in the same process: login by password
  and by token, a synthetic set, an unlock event, hardcore never on, one
  User-Agent on every request, no secret in the log, nothing sent in a
  harness run; from RA-003 the pause, the pop-ups, a Suspend Point's
  progress, the server's own notices and a run with a debug switch),
  with the login-store rules, `test_ra_play.sh` (the fair-play list
  and the pop-ups' model on a made-up clock) and, from RA-004,
  `test_ra_menu.sh` (the pages' lines, the keyboard's keys, the masked
  field, the three settings, a badge's name, address and decoding) and
  `test_ra_client.sh`'s menu case (a login from the page, the list, and
  badges fetched, kept, refused and made ready).
  `test_http_transport.sh` covers the request transport (a POST's body,
  type and agent, an error status with its body, a cancel).
  `test_ra_stub_server.py` holds what the two ROM tools below give a run
  on each host (RA-MAC).
- With the ROM, hidden and silent: `scripts/port/ra_stub_server.py --exe`
  runs a `GE_RA_TEST` build against its own server on 127.0.0.1 with a
  synthetic set, expecting a `ge: ra: unlocked` log line. From RA-002 the
  set is keyed to state the run can reach (the stage, Bond's health).
  From RA-003 it also expects each unlock's pop-up, the rich presence
  line in the first ping, and two paused runs (a setting, a debug
  switch) that unlock and send nothing. From RA-004 it serves stand-in
  badges, one of them not a picture and one missing, and expects each
  asked for no more than twice and the good ones kept for the next run.
- Against RA itself, run by the owner: `ra report`, then a play-test of
  a few achievements in `build_win/IronSights.exe`
  (`worktree_build.py --install`) before a push that changes what a player
  meets.
- The standing checks: `bun scripts/bright-builds-check.ts all`, settings
  placement and reset, the inventory and What's New checks, and the 64-bit
  gate (`lp64_diagnostics.py gate`, `narrowing --check`,
  `unprototyped --check`, `lp64_casts.py check`,
  `lp64_overlays.py check --no-defects`).

## Milestone status

| Milestone | Status | Notes |
|---|---|---|
| RA-000 | Done (2026-12-20) | This plan, its `AGENTS.md` line and FORK-136. Documentation only: no game code, build or render. The facts under "Why, and on what terms" were read from RA's docs page on 2026-12-20; the forum announcement and the set's page were not read (a bot check refused them). The repository facts under "The main work" were read from the sources named there. |
| RA-001 | Done (2026-12-20) | Built only with `-DGE_RETROACHIEVEMENTS=ON`, which no release configures. rcheevos 12.5.0 vendored; the request transport and pump; the rules, login store and client; `ra login`, `ra logout` and `ra status` in the tilde console, the password on a line the console never shows or keeps. Reads no memory, so nothing of a real set can unlock. Checked by `test_ra_client.sh` (32 and 64 bits), `test_http_transport.sh`, `ra_stub_server.py` against a 32-bit Windows test build (password login, then token login), and the 64-bit gate with two extra trees that have the switch on. No request has gone to RA itself. Differences from this plan as first written: the login is the console's, not a screen's (RA-004 has the screen); `portRaFrame(0)` idles in place of a separate `portRaIdle`; and three pieces were added (the rcheevos prefix header, `GE_RA_TEST`, `worktree_build.py --define`). FORK-136 has the figures. Next: RA-002, which starts with the owner's own login in a build with the switch on. |
| RA-002 | Done to its gate (2026-12-21); RA-003 is done, below | The memory view (`port_ra_memory.c`), the US map (`port_ra_memmap_us.c`), `ra report`, the study build (`GE_RA_STUDY`: every reference with its size and chain, each achievement's references and description, the report run and `GE_RA_STUDY_PEEK`) and `ra_coverage.py` are built and tested. **Coverage of the real set: 141 of 141 achievements supported.** The set shares 91 fixed addresses and 35 worked-out references: 64 fixed addresses are in the game's data and bss and all are in the map but one byte of the alarm sound's pointer; its pointer chains start at `g_CurrentPlayer` and `g_ChrSlots` and are in the map (123 of 141, 2026-12-20). **The heap study (owner's choice at the gate):** the console's level memory is worked out from where its bss ends and each level's own sizes, and 25 of the set's 26 fixed heap addresses are rows of the map: 15 members of the first player's record at the address each level's room memory gives, and 10 members of object records in Silo, Streets, Control and Bunker 2. **Owner decision, 2026-12-21:** such a record's members read 0 while its level is not loaded, the one exception to the rule against answering zeros, which brought 14 more (137). **The two notes (read in the owner's browser with the owner's say, 2026-12-21):** the alarm pointer's byte tells whether the alarm is sounding, so `ptr_alarm_sfx` now reads as a stand-in address in the console's sound memory while it is set, which brought 1 more (138). The 3 left read a byte of the console's main thread stack, which its note says is above 0 in play, at times 0 there too, and not to be relied on. **The stack byte (owner's request and decision, 2026-12-21):** it is `0x5086` below the main thread's first frame, where only the texture decoders' frames reach by the ROM's own code, so the console holds there what a decode left in one of their tables and no state of the game; the port cannot work that out, and the map answers 0 until a level has been loaded and 1 after, the second exception to the rule against made-up answers, which brought the last 3 (141). Decisions made here, for the owner to confirm: the console's low memory is answered from the ROM; heap records reached by pointer have stand-in addresses in the expansion memory; a guard slot past the level's count is not answered (rcheevos takes it as 0). Supported means answered: no achievement has been earned in play, nothing was compared with a console or an emulator, what the set compares the 0 answer with was not read, the stack byte's answer is never 0 in play as the console's at times is, 13 of the supported ones read a prop or guard slot by number, which the fork's extra spawns can move, and the map has run on the 32-bit Windows build only. RA-003's play-test is where a wrong row would show. |
| RA-003 | Done (2026-12-21, on the owner's word after four play-tests) | The fair-play list (`port_ra_fairplay.c`: the six settings and 33 debug switches; Explosive Rounds pauses at Explosive, not at Visual), the pause, Suspend Points (the set's progress beside a point, in `<its file>.ra`, restored on a load or reset when the point has none), the pop-ups (`port_ra_toast.c`, drawn by `port_ra_game.c`: unlock, login summary, completion, errors, the pause and its end, the progress line, the challenges, and since the owner's play-tests: pop-ups placed under what spans the top of the screen, text near the objective card's size, a whole description on up to four lines with the time to read it, 7 s of drawn time for an unlock, each challenge a small mark with no text, explained once a session as it starts and said once a mission when it is lost (since 2026-12-26 only when it is lost after the mission's play has begun: the real set's timed challenges end in a mission's load, where the game zeroes its mission timer, and begin again as the opening shot ends, and that end is logged and not said); a challenge shown only in a mission its description names, at the difficulty it names and no other, since the real set's Depot challenge is under way in every mission at every difficulty and the set earns an achievement only at its own difficulty; a control, Achievement Challenges, H and the Standard layouts' left shoulder, that opens the marks into cards and is named beside them; and marks that dim to 25% when left alone for 3 s, as the health and armour gauges do), a key's pickup chime for an unlock and completion (the lift's bell at first; `ra sound [number]` and `ra music [number]` in the console play any of the ROM's sounds and music tracks to choose by; a music cue for an unlock is deferred: the owner found no track that suits), and rich presence, which rcheevos evaluates and sends with its ping. **Differences from this plan as written, for the owner to confirm:** while paused the set's logic is not run at all and the set's progress is reset when the pause ends, since rcheevos' spectator mode alone marks what is met as earned for the session; a debug switch and the study report run set spectator mode before the set loads, so neither starts a session (the report run no longer shows the owner as playing, and can be run into a mission); the sound plays as each pop-up comes up, not as the achievement is earned; the server's own notices ("Unknown Emulator" until RA-005 registers the User-Agent) are shown as notices, never as unlocks; and the cost is the client's own count, not a profiled smoke run: **84 microseconds a 60 Hz frame** with the real set's 141 achievements active, in Dam and Control, hidden, on the 32-bit Windows build (0.5% of a frame). Checked by `test_ra_play.sh` (new) and `test_ra_client.sh` at 32 and 64 bits, `ra_stub_server.py` (four runs: password, token with the presence line in its ping, a paused setting, a debug switch), a sound capture of the bell, and the 64-bit gate with two trees that have the switch on. **Played:** the owner earned achievements on Dam and on Runway (Secret Agent) in a build with the switch on, and marked the milestone done; none unlocked wrongly. **Not verified:** Suspend Points with a set loaded are held by the harness only; the Achievement Challenges control was not tried on a controller; several challenge cards at once were not pictured; the real set's rich presence line was not looked at. No pop-up or sound setting yet (RA-004's page). Next: RA-004. |
| RA-004 | Done (2026-12-23, on the owner's word after play-testing the installed builds) | The Achievements subsection in both menus (Account, Achievement List, Achievement Pop-ups, Challenge Marks, Unlock Sound, Reset This Page), the account page, the login keyboard on keyboard, mouse and gamepad, the list, and badges fetched and kept when a set loads and made ready in the menus and each stage's load. **After the owner's first look (2026-12-22):** the folder's list, one run of about 35 screens with the earned last, became an index of groups, each on a page of its own (Earned, Challenges Under Way, Almost There, a mission each, General, Cannot Be Earned Here), with badges two rows high (36 units, the owner's choice over three rows). **Confirmed by the owner (2026-12-22):** the watch's list is the mission being played and its Account page does not log in (no keyboard there); an achievement not yet earned shows its own badge drawn dark, not RetroAchievements' grey one; browser touch is unsupported, since the browser build cannot have achievements yet. **The owner's play-tests (2026-12-22 and 23):** the first found only locked achievements in the list, which led to the groups, the two-row badges and the share earned; the last tried View on RetroAchievements, which opened the browser at the game's page, and the owner marked the milestone done. **Not verified by this work** (the owner did not say which of these were tried): the keyboard and the pages on a controller, the watch's pages by hand, and RetroAchievements' own badge files, since no request went to it from a session; every picture here is from a hidden run that put the page up by a switch. Checked by `test_ra_menu.sh` (new) and `test_ra_client.sh` at 32 and 64 bits, by `ra_stub_server.py --exe` with stand-in badges, and by hidden captures; FORK-136 has the figures. |
| RA-X64 | Done (2026-12-23) | Added 2026-12-23 with RA-MAC and RA-TV, before RA-005 (owner decision). Windows x64 and Linux x86_64 build and run with the switch. The study report reads the real set on both: 141 achievements, 0 unsupported, the same report as the 32-bit build's. The map's answers were compared with the 32-bit build's over 599 addresses of every region in 27 cases (the 20 missions, six again without invincibility, the title): in 26 the two simulation traces are identical and none of 771,512 answers differs; Jungle differs because the 32-bit game plays it differently (FORK-089's special-portal walk), and with that one recorded patch on a temporary 32-bit build its traces match and none of its 29,351 answers differs. Linux: the four harnesses pass at both widths and the stand-in server check passes, the first POST by Linux's request code. One fault fixed: a macro redefinition warning in `port_ra_memmap_us.c`. **Left to the owner:** (1) the fair-play list: Reinforcements above Original renumbers a level's props, which 3 achievements read by number, and it, Visual Dead Bodies Kept, Explosive Rounds at Visual and Unlimited Explosions change which slot a later guard or prop takes; none was on the list (the slot-number achievements are 5, not 13). **Decided the same day: Reinforcements above Original pauses achievements** (decision 1, added); the other three stay off the list. (2) An unlock still waiting when the game closes is lost; while the game runs it is sent again until accepted. **Decided the same day: it stays as it is**, with nothing kept across runs. (3) The play-test list in FORK-136. Not covered: the alarm pointer while an alarm sounds, a real display on Linux, play on either 64-bit build. |
| RA-MAC | Done (2026-12-24) | Built and checked on the Mac on 2026-12-23, and marked done by the owner after two sessions of play there. On an Apple M4 Max, macOS 27.2.1, Apple clang 21.0.0. The build switch takes a macOS tree and refuses an Apple TV one (two configure tests). No file under `src/` or `port/` changed: the client compiles on the Mac with no warning in its code, the gate compiles the switch-on tree's 498 files with none failed, and the narrowing check finds nothing new. `ra_stub_server.py` against a Mac test build passes its five runs in 54 s (the password in a POST body, the token with its ping, the two setting pauses, the debug switch) as `IronSights/1175-g522945285 (macOS) rcheevos/12.5`: the first POST by the Mac's libcurl. A run from a stand-in bundle with a home of its own left the login in that home's `Library/Application Support/Iron Sights`, mode 600 in a folder of mode 700, and the password nowhere. The 20-mission smoke passes on the switch-on tree, and no run touched the real player's folder or icon cache. The two ROM tools follow the Mac's run rules and give no run a `GE_DATA_ROOT` (`test_ra_stub_server.py`; a fresh review of the change found that gap, closed before the push), and CI's macOS video tree has the switch on. The bundle run was a one-off script, since removed. **Not covered by any run:** HTTPS to RetroAchievements through the Mac's libcurl (the stand-in server is plain http), the real set on a Mac, a login typed by hand, play, View on RetroAchievements and the pointer after it, and a real bundle with the switch on (no release tree has it). Those are the owner's part; FORK-136 has the list. **The owner's two sessions (2026-12-24):** the login by password succeeded over HTTPS against the real server, the set read as 141 achievements with 0 unsupported, the 161 badges were made ready, and three achievements earned on Dam (Secret Agent) were awarded and acknowledged, with no late-load line during the mission; the next start logged in by the token, View on RetroAchievements opened two pages (the first for one 310 ms frame in the menus), and the logout removed the login file. The owner reported that typing and paste both worked in the login keyboard (FORK-142). Not reported when the owner marked it done: the pointer after the browser and a windowed run. The study report was not run: the two sessions printed its expected figures, and it needs a stored login. |
| RA-TV | Done (2026-12-24) | Marked done by the owner after a session of play on the Apple TV. The design is in "RA-TV - Apple TV" above, approved by the owner that day. Built the same day on an Apple M4 Max with the tvOS 27.2 simulator. The TV's request code has a request form (`portTvosHttpRequest`: POST, the caller's User-Agent, the status, error answers with their bodies) behind the shared transport; `login.ini` is in the store as its one private file, stored at once on a login and removed at once on a logout; the client names `tvOS` and uses a real-time clock there, since rcheevos' own falls back to processor time; the build switch takes an Apple TV tree; CI's two tvOS picture trees have the switch. `ra_stub_server.py` under `tvos_sim.py run` passes its eleven runs in the simulator in 379 s as `IronSights/1191-g2e668c3c9 (tvOS) rcheevos/12.5`. In the simulator's app: a login restored private after the caches were emptied, a token login, the badges fetched again; no login after a logout and a quick exit; one ping and no burst after 120 s away; the first ping 31.4 s after the session. Installed on the owner's Apple TV 4K (3rd generation) that day as build 1199, with the owner's say; the owner went through the list (the login with the remote, the badges, one achievement on Dam, a relaunch logged in by the token, the Home screen and back, a logout) and reported that all of it worked, the first HTTPS login to the real server from tvOS. No log was read from the television. Not run: a purge by tvOS itself. The scheduled update job has the switch since the owner marked this done; it runs its checkout's copy of the tool, so the change takes effect one install later, and no scheduled run with the switch has happened as this is written. FORK-136's "Apple TV (RA-TV)" has the figures and the owner's list. |
| RA-005 | Done (2026-12-26) | Follows RA-X64, RA-MAC and RA-TV. The browser build is not supported for now (decision 3, 2026-12-23). **Prepared (2026-12-24), with nothing a player meets changed:** rcheevos' MIT notice is in every Windows, Linux and macOS package as `rcheevos-LICENSE.txt` (it was only in `tools/THIRD_PARTY_NOTICES.txt`, which no package carries), and the packagers refuse a study tree as they do a test tree. **The switch (2026-12-26), on the owner's word after the report of the runs:** on in all five release trees (Windows x86 and x64, Linux i686 and x86_64, macOS arm64), with the `WHATS_NEW.md` line and the player documentation in `README.md` and each `START-HERE.txt`. Before it, with the switch on locally: both Windows games and both Linux games built, the Linux ones packaged and smoke-tested, `ra_stub_server.py`'s eleven runs passed on Windows x86, Windows x64 and Linux i686 (that game's first with the client, in a container), the four `test_ra_*.sh` harnesses passed at both widths, four stages' late loads were the same with and without the client, and the 64-bit gate passed. **Not run:** any Linux package on a real display, a GPU or a Steam Deck; a release-configured game with the client as a player (a login from a package, HTTPS through a Linux package's libcurl, an achievement on a 64-bit Windows or Linux game); the macOS package with the client, which only CI builds. **The release:** native build 784.1, built from `969b393c`, which contains the switch-on commit `ecbf40e3` (that commit's own run was cancelled by two later pushes). Every job of its CI run passed, macOS included. The two Windows zips, the two Linux archives, the two Steam Deck zips and the Mac's disk image were downloaded and read: each holds `rcheevos-LICENSE.txt` byte for byte, its `START-HERE.txt` section and a game with the client. No published package was started. The answer on the issue was posted that day, on the owner's word. The owner sent the message to RAdmin that day too; until RetroAchievements lists the client, a session may open with their "Unknown Emulator" notice. FORK-136's "The release (RA-005)" and "Validation (RA-005)" have the detail. |
