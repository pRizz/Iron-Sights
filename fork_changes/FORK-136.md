# FORK-136 — RetroAchievements: client skeleton behind a build switch (off in releases)

**Status:** in progress, and in no release. The owner accepted
[the plan](../scripts/port/retro_achievements_plan.md) on 2026-12-20, after
a player asked for RetroAchievements in
[issue 19](https://github.com/pRizz/Iron-Sights/issues/19). RA-000 (the
plan) and RA-001 (the client skeleton) are done, and RA-002 (the memory
study) has its first piece, `ra report`. The code is built only with
`-DGE_RETROACHIEVEMENTS=ON`, which no release configures until RA-005, so
nothing a player meets has changed and `WHATS_NEW.md` has no line. Each
later milestone updates this entry and the plan's status table.

**Inherited behaviour:** upstream has no achievements beyond the original
game's own unlocks (cheats earned by mission times) and no connection to
RetroAchievements. Neither had the fork.

**The plan (RA-000):**

- RetroAchievements' terms for ports, read from its docs page on
  2026-12-20: casual mode only (no hardcore unlocks, no leaderboard
  entries), the original game's existing set as it is, one unique
  User-Agent on every request, the token stored and never the password, no
  hardcoded game id or trigger logic, and reads of console RAM addresses
  answered from the port's native variables.
- The main work: the set reads N64 RAM by address, and this port has no N64
  RAM image (host globals, a 64 MB host arena, host pointers, little-endian
  data). The plan answers each read through a table of N64 addresses to
  native variables and record fields, and fails a read the table does not
  cover, so an achievement the port cannot answer shows as Unsupported and
  never unlocks by mistake.
- The owner's two decisions: achievements pause only while a cheat-like
  feature is on (No Clip, Unlock All, Enemy Boxes, Enemy X-Ray, Explosive
  Rounds, Ludicrous Sprint, a debug switch that changes play) and stay
  active with ADS, sprint, leaning, Suspend Points and the original cheat
  menu; and desktop builds (Windows x86 and x64, Linux, Steam Deck) come
  first, with the browser, macOS and Apple TV later.
- A study gate: how much of the set can be answered is unknown until the
  addresses it reads are seen, so RA-002 measures the coverage and stops for
  the owner's decision before any menu or pop-up is built.

**Now (RA-001), in a build with the switch on:**

- **rcheevos 12.5.0** (MIT) is vendored unmodified in
  `port/third_party/rcheevos` ([its note](../port/third_party/rcheevos/VENDORED.md)
  has the source, the hash and how to update). The game compiles 25 of its
  files (`RCHEEVOS_SRC` in `CMakeLists.txt`) as an object library without
  the game's include folders, with disc, zip and encrypted hashing compiled
  out. `port/src/port_ra_rcheevos_prefix.h` is read ahead of each: the game
  defines its own `isalpha`, `isdigit` and `isspace` (`src/str.c`: an
  unsigned char argument, and no `'\r'` among the spaces), which MinGW's
  link refused beside the C library's and a Linux link would have given
  rcheevos silently, so its files get the C locale's three; and on Windows
  its clock is `QueryPerformanceCounter`, since MinGW's `clock_gettime` is
  in a library the game does not link.
- **The client** (`port/src/port_ra_client.c`) is made only when a login is
  stored or the player logs in; with neither, nothing is made and nothing
  is sent. It turns hardcore off as it is made (rc_client starts in it) and
  nothing turns it on. It signs in with the token, loads the game by the
  ROM's RetroAchievements hash and logs the session as `ge: ra:` lines. The
  hash is taken when `romdata.c` accepts the image, before any of it is
  converted in place: 23 ms on this laptop, at boot, and only in a run that
  can use it.
- **It reads no game memory.** Every read fails, so rcheevos disables each
  achievement that reads memory and reports it as unsupported. None of a
  real set can unlock in this milestone; the memory map is RA-002.
- **Each tick** `src/boss.c` calls `portRaFrame(g_ClockTimer)` after
  `lvlTick()`: the set's logic runs once for each 60 Hz field the tick
  covered (at most 12), and the client only idles while the simulation is
  held. With no client the call is one test. It draws nothing and asks the
  GL driver nothing.
- **Requests** go through a new request form of the shared transports
  ([FORK-052](FORK-052.md): a POST body, the caller's User-Agent, any status
  with its body) and `port/src/port_http_async.cpp`: a worker thread a
  request, and `portHttpAsyncPump`, which `portRaFrame` calls directly and
  which hands each finished request to its function on the game thread. So
  every rc_client call is on the game thread, and a later browser build can
  keep its pause rule (rc_client's request function is called through a
  pointer; it only starts a request and returns).
- **The User-Agent** is `IronSights/<build number>-g<commit> (<OS>)
  rcheevos/12.5`, one on every request, built by `portRaUserAgent`
  (`port/src/port_ra_core.c`), which refuses a part that would break the
  form.
- **The login** is in `Data/RetroAchievements/login.ini` beside the game:
  the username and the token (a write that fails removes the file),
  readable by the owner only where the system has file modes. It is outside
  `midas.ini`, so Reset Settings never touches it. The password is
  handed to rcheevos and wiped; it is never stored or logged. The token is
  never logged, and neither is a request's URL or form, which hold it.
- **Logging in, until RA-004,** is the tilde console's `ra` command
  (`port/src/port_console.c`): `ra login <username>` then asks for the
  password on a line the console draws as stars and never prints, logs or
  keeps in its history (`portConAskSecret`, new; Esc or closing the console
  cancels); `ra logout` forgets the login; `ra` or `ra status` says where
  things stand. **Input deliberately unsupported:** this is keyboard only,
  and the console cannot type a backtick or a tilde (they close it) or a
  line over 120 characters. That is why the switch stays off in releases:
  RA-004's account page gives every input a way.
- **`ra report`** (RA-002's first piece) writes
  `Data/RetroAchievements/coverage.txt` beside the login file: the loaded
  set's achievements, each marked supported or unsupported by this build,
  and every address the set read that got no answer, with the sizes asked
  for and the N64 address each stands for (`portRaN64Address`: the same
  offset for a 32-bit read, bit 1 flipped for a 16-bit one, bits 0 and 1
  for an 8-bit one). rcheevos reads every address once as it loads a set
  and never again once a read fails, so keeping the list (at most 4,096
  addresses, 32 KB) costs play nothing. The file names what
  RetroAchievements' set reads, so it stays on the player's machine: it is
  never logged or sent, and its first lines say not to commit or share it.
  The memory map is written from it.
- **A study build** (`-DGE_RA_STUDY=ON`, default `OFF`, in no release)
  adds to that file what the list above cannot show. The owner's first
  report (2026-12-20, the real set: 141 achievements, all unsupported, 100
  addresses) showed why: rcheevos checks each address with a one-byte read
  as it loads a set, so the list has no real sizes, and a read through a
  pointer shows only as an offset from zero, with nothing to say which
  achievements wait on which address. `port/src/port_ra_study.c` writes
  every reference the set shares with its size and N64 address, each
  worked-out reference with its parent, operator and modifier (a pointer
  chain), and for each achievement the references its logic reads through
  any chain. It writes where the set looks, never what it compares or
  counts. It is the one file that reads rcheevos' internal records (the
  headers in its `src` folder), so it is compiled as rcheevos is, apart
  from the game's files, and the client never depends on those records: an
  rcheevos update that changes them fails only this file.
- **A run that is not a player's** (any of `GE_FRAMES`, `GE_WINDOW_HIDDEN`,
  `GE_BENCH`, `GE_INPUTPLAY`, `GE_SHOT` and the other harness variables
  listed in `port_ra_core.c`) never hashes the ROM, makes the client or
  sends anything, and `ra` says so.
- **The switches.** `GE_RETROACHIEVEMENTS` (default `OFF`) is refused for a
  browser, Xbox, Apple, comparison or lab tree. `GE_RA_TEST` (default `OFF`,
  needs the first) lets a build send its requests to `GE_RA_TEST_HOST` when
  that is an address on 127.0.0.1 and start the client in a hidden run; no
  release configures it, and `package_windows.py` and `package_linux.py`
  refuse a tree that has it. `worktree_build.py --define` builds a worktree
  with either ([FORK-102](FORK-102.md)).

**Hooks in files other work shares:** `src/boss.c` (four lines after
`lvlTick()`, under `GE_RETROACHIEVEMENTS`), `port/src/romdata.c` (four lines
where the image is accepted, under the same), `port/src/port_console.c` and
`port_console.h` (the secret line, compiled always and unused without the
switch; the `ra` command and its help line under the switch),
`port/fast3d/enhanced_fonts_download.h` and `enhanced_fonts_http.cpp` (the
request transport), `CMakeLists.txt`, `.gitignore` (`port/third_party` is
tracked), `.bright-builds-rules-checks.tsv` (the vendored folder's length
exception) and `tools/THIRD_PARTY_NOTICES.txt` (rcheevos' licence, marked
as in no release yet).

**Sources:** [the plan](../scripts/port/retro_achievements_plan.md);
`port/src/port_ra_client.c`, `port_ra_core.c`, `port_ra_login.c`,
`port_ra_rcheevos_prefix.h`, `port_http_async.cpp`;
`port/include/port_ra.h`, `port_ra_core.h`, `port_http_async.h`;
`port/third_party/rcheevos`; `scripts/port/test_ra_client.{sh,c}`,
`ra_stub_server.py`; `AGENTS.md` (the line under Repo-Local Guidance that
names the plan and its rules).

**Validation (RA-001, 2026-12-20):**

- `bash scripts/port/test_ra_client.sh` passes at 32 and 64 bits in the
  goldeneye image and runs in the Windows release workflow's tests step.
  It compiles the client, the rules and the login store with `-Wall -Wextra
  -Werror` beside rcheevos and a stand-in server inside the test, and
  holds: the rules (User-Agent form, names, the login file's text, a
  harness run); nothing sent before a login; a cancelled and a refused
  password login, neither stored; a password login that stores the name
  and token and no password; a second start that logs in by token; casual
  mode on the session and the award (`h=0`); one User-Agent on every
  request; an achievement that reads no memory unlocking on its third
  frame while one that reads memory is unsupported and never unlocks; no
  leaderboard entry; neither the password nor the token in the log; logout
  deleting the file; a harness run sending nothing; a stored login kept
  when no server answers; and `ra report`'s file (the unsupported
  achievement, the read behind it as `0x000001  1 -> 0x80000002`, no token)
  with none of it in the log. Writing the report's check showed the
  harness compiling the client with a 64-bit `time_t` at 32 bits while
  rcheevos had the default: rc_client's records hold a `time_t`, so a field
  after it read wrong. The harness now gives the large-file flags to the
  login store alone, as `CMakeLists.txt` does. The harness compiles the
  study file too (its only compile in CI) and holds, for a made-up
  achievement that reads a byte through a 32-bit pointer, the pointer's
  line (`0x000010 32 0x80000010`), the chain (`M0 = D1:32 read-at 0x4 ->
  8`) and each achievement's references (`7003: D1 M0`).
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`,
  on a worktree build with both switches: the 32-bit Windows game, hidden
  and silent, twice in one folder against the script's server on
  127.0.0.1. First with no login stored: `ra login` given to the console
  and a made-up password typed through the console's own keys (a test
  build reads it from `MIDAS_RA_TEST_PASSWORD`), which reached the server
  as typed and was in no log and no file, and left the name and token in
  the login file. Then again, logging in by that stored token. Each run
  loaded the made-up set (2 achievements, 1 unsupported), unlocked the one
  that reads no memory and told the server, in four requests (`login2`,
  `achievementsets`, `startsession`, `awardachievement`) under
  `IronSights/1128-gdcbd9865d (Windows) rcheevos/12.5`, with the token in
  no file but the login file. The script removes its copy of the game and
  its folder. Its first version failed on the password in the log: the
  game lists every `GE_` variable at startup (`sysstubs.c`) and the test
  had passed the password in one, hence the variable's name. Nothing the
  game reads for a real login is in the environment.
- The same script on a build without the switches: the game booted, ran
  1,200 frames, logged no `ge: ra:` line and sent the server nothing.
- `bash scripts/port/test_http_transport.sh`: the request transport's seven
  checks pass with libcurl at 64 bits (the image has no 32-bit libcurl, so
  that width holds every transport empty, as before); WinHTTP's was
  exercised by the run above. `test_enhanced_fonts.sh` passes.
- `python scripts/port/test_distribution.py`: the new refusal test passes
  on Windows and in the image; the two older failures FORK-102 records
  (one on each host) are unchanged.
- The 64-bit gate in the goldeneye image (GCC 13), 10 min 8 s for five
  trees: `lp64_diagnostics.py gate` over CI's three trees compiled 402,
  453 and 451 files with none failed; `narrowing --check` (0),
  `unprototyped --check` (3 calls, all allowed) and
  `lp64_pointer_types.py check` (121, as pinned) pass;
  `lp64_casts.py check` (24, all allowed) and
  `lp64_overlays.py check --no-defects` (1,663 sites, all reviewed) pass on
  the host. Two more trees configured with the switch on, Linux and MinGW
  x64, compiled 482 and 480 files with none failed and no narrowing; the
  new files have no unprototyped call. CI builds no tree with the switch
  on yet: until RA-005 turns it on, the harness is what CI compiles of the
  client, and it does not compile `port_http_async.cpp`.
- The Windows game builds with the switch off (none of the new files
  compiled, no warning) and with both on (no warning).
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `settings_placement.py`, `settings_reset.py`, `perf_markers.py`,
  `test_harness_widths.sh`, the inventory and What's New checks.
- No benchmark and no gallery: nothing drawn changed, and a build without
  the switch compiles none of the new files; its only changed code is the
  console's secret line, which nothing calls, and the transports'
  refactor, which the transport harness covers. No late-load audit: the
  one new piece of load-time work (the hash) is at boot and in no shipped
  build.
- **Not done, not verified:** no request has been sent to RetroAchievements
  itself; the first is the owner's own login, in RA-002. A Linux game was
  not linked or run with the switch on (its client, transport and 64-bit
  compile were checked as above), and neither was a Windows x64 one. The
  password line was not typed by hand in a window, only through the
  console's key functions in the run above. Not read: RetroAchievements' forum
  announcement and the set's page (a bot check refused both), so the set's
  size in the plan (141 achievements) rests on a search snippet.
