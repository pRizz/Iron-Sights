# FORK-136 — RetroAchievements: client, memory map, play and menus, in the releases since 2026-12-26 (casual mode)

**Status:** in the releases since 2026-12-26 (RA-005), on the owner's
word: the Windows x86 and x64, Linux i686 and x86_64 and macOS release
trees are built with the client, as the Apple TV build has been since
RA-TV. The browser build has none. "The release (RA-005)" at the end has
what was run before the switch and what was not. The owner accepted
[the plan](../scripts/port/retro_achievements_plan.md) on 2026-12-20, after
a player asked for RetroAchievements in
[issue 19](https://github.com/pRizz/Iron-Sights/issues/19). RA-000 (the
plan) and RA-001 (the client skeleton) are done, RA-002 (the memory
study) has reached its gate, the map answering all 141 of the real set's
achievements, and RA-003 (play: the fair-play pause, Suspend Points,
pop-ups, the sound and rich presence) is done: built, checked by
harness and stand-in server, and played by the owner, who earned
achievements on Dam and Runway and marked it done on 2026-12-21. RA-004
(the menus: the Achievements subsection, the account page and its
keyboard, the achievement list and the badges) is done: built and
checked by harness, stand-in server and hidden captures (2026-12-22),
and marked done by the owner on 2026-12-23 after play-testing the
installed builds. After the owner's first look its Achievement List
became an index of groups, each on a page of its own, with badges two
rows high and the share earned beside each count, and the Achievements
page gained a row that opens the game's page on the site. On 2026-12-23
the owner put three milestones before the release: RA-X64 (the 64-bit
Windows and Linux builds run and compared), RA-MAC (macOS) and RA-TV
(Apple TV). RA-X64 is done (2026-12-23, "Validation (RA-X64)" below):
the 64-bit map answers as the 32-bit one does in the same game state.
On its evidence the owner put Reinforcements above Original on the
fair-play list the same day, and decided that an unlock lost at exit
stays as it is. RA-MAC was built and checked on the Mac on 2026-12-23
("macOS (RA-MAC)" below) and marked done by the owner on 2026-12-24,
after two sessions there in which the login, three unlocks, the
restart by the token, View on RetroAchievements and the logout worked.
RA-TV was designed with the owner on 2026-12-24 (the plan's "RA-TV -
Apple TV") and built and checked in the tvOS simulator the same day
("Apple TV (RA-TV)" below); the owner then played it on the Apple TV,
reported that every step of the list worked, and marked it done that
day. RA-005 (the release) turned the switch on in the five release
trees on 2026-12-26 and is done: native build 784.1 is the first with
the client ("Validation (RA-005)" at the end). The
browser build has no achievements for now ("The other platforms"
below). The
code is built only with
`-DGE_RETROACHIEVEMENTS=ON`, which each release tree's configure line
carries since RA-005; a tree without it has none of this, and no
achievements. `WHATS_NEW.md` has its line under 2026-12-26. The sections
below are each milestone's record as it was written, so one from before
RA-005 that says no release has the switch was true on its day.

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
  Rounds, Ludicrous Sprint, a debug switch that changes play; and, since
  2026-12-23, Reinforcements above Original) and stay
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
- **It answers the set's reads from a memory map** (RA-002). A set reads
  the console's memory by address, and this port has none: its variables
  are the host's and little-endian, its records are where the host put
  them and its pointers are the host's. `port/src/port_ra_memory.c` (pure:
  no game, no rcheevos) turns a read into bytes through a map of regions
  in address order, each a list of fields: values in the host's byte
  order, given most significant byte first as the console holds them; one
  member of every record of an array, as a column with a step; a host
  pointer, read as the N64 address of the record it points at (null is 0);
  and a word worked out from a record the host packs differently. A read
  is answered whole or not at all, and a byte the map lacks is never made
  up. `portRaMapCheck` refuses a map out of order, overlapping or with a
  bad row, and the client then answers nothing.
- **The US game's map** is `port/src/port_ra_memmap_us.c`: 22 rows of the
  game's data and bss, `g_Props`, `g_playerPlayerData`, and three records
  the set reaches through a pointer. Each row is an N64 address and the
  decomp's name for what is there. The sources carry the address in a
  comment for about half of them; the rest were worked out from each
  file's declaration order and the link order (`ld/game.data.ld.inc`,
  `ld/game.bss.ld.inc`) and, for data, checked against the initial values
  in the ROM's decompressed data, which also showed `propobj.c`'s first
  five address comments to be 8 too high. A compile probe confirmed every
  member's offset at 32 bits, and the map asserts them there, so a member
  that moves fails the build. Members are named (`offsetof`), so a 64-bit
  build, whose records are laid out differently, answers the same.
  - A record on the heap gets a **stand-in address** in the expansion
    memory, which this game never uses: `g_CurrentPlayer` reads as
    `0x80400000`, `g_ChrSlots` as `0x80410000` and the tile under the
    player's prop as `0x80440000`, and a read there is answered from the
    record's members. A pointer into `g_Props` reads as the console's own
    address, since that array is where and how the console has it (its
    first 600 records; the port's is longer).
  - **The console's own low memory is answered from the player's ROM**
    (decision of this milestone): the code the ROM starts with, which the
    console copies to `0x80000400` and never changes (the game's data
    begins where it ends, `0x80020D90`: the ROM's compressed data starts
    at that offset), and the four exception vectors, each the same four
    instructions found in that code, with zeros between as nothing writes
    there. A set reads these when it follows a pointer that is null, and an
    emulator answers with what is there; answering the same keeps a
    condition from seeing a value the set's author never saw.
  - **The console's level memory** (the heap study, 2026-12-21). The set
    reads 26 fixed addresses in the console's heap. The console starts
    each level's memory where its bss ends, `0x8008E360` (the ROM's first
    instructions clear `0x31080` bytes from `0x8005D2E0`), and fills it in
    one order with sizes the level's settings and files give, so what a
    level allocates as it loads is at one address for the whole level.
    The port lays its own level memory out differently (larger buffers,
    files read another way), so the map works the console's addresses
    out: room memory (the level's `-ma` setting in KB,
    `memallocstringtable` in `src/boss.c`), the first player's record
    (`0x2A80`), display lists (2 x `-mgfx` KB), vertices (2 x `-mvtx` KB),
    textures (`-mt` KB), the image table (`0x2400`), two fonts (`0x24B0`,
    `0x3540`), the background file's header (up to its second room's
    point table, rounded up to 16 bytes; the port does not allocate it),
    the stan file, the vertex store (`0x81B0`; `0x41A0` in Streets and
    Depot), three lookup tables (`0x400`, one by the level's rooms,
    `0x2000`), then the object file. 25 of the 26 addresses are:
    - **15 members of the first player's record**, at `0x8008E360` plus
      the level's `-ma` KB: `crouchpos`, `bondarmour`,
      `field_488.collision_position` (x and z), `hands[0].weaponnum`,
      `hands[0].weapon_ammo_in_magazine`, `ammoheldarr[28]`, `bondmesscnt`
      and `equipcuritem`, each at the address one level's `-ma` gives
      (Facility 160, Silo 150, Surface 2 350, Statue 220, Streets 290,
      Depot 300, Jungle 200, Control 200, Caverns 250, Cradle 250). The
      map has the record as one region from `0x8008E360` with a place for
      each distinct `-ma` of the game's table, counted from the table on
      first use; the place in use is the loaded level's
      (`tokenFind(1, "-ma")`, the setting the level load itself reads),
      and the record is `g_playerPointers[0]`. The stand-in address stays
      for reads through `g_CurrentPlayer`.
    - **10 members of records in four levels' object files**, at the
      address the console loads the file at plus the record's offset in
      it. Each is a region of its own, found by stepping through
      `g_CurrentSetup.propDefs` to the object's number while that level
      is loaded, and refused when the object there is of another kind
      (and, on a 32-bit build, at another offset in the file):

      | Level | stan file | background header | room table | object file at | records read |
      |---|---|---|---|---|---|
      | Silo | `0x14630` | `0x1E90` | `0x160` | `0x801BFFA0` | object 127, a door: `openPosition` |
      | Streets | `0xA070` | `0x13E0` | `0xE0` | `0x801C3AA0` | object 116, a vehicle: `flags` |
      | Control | `0x120A0` | `0x2CA0` | `0x170` | `0x801CDC30` | objects 62, 64 and 66 to 70, drone guns: `flags` |
      | Bunker 2 | `0xB0A0` | `0x1860` | `0x120` | `0x801D57A0` | object 77, a door: `openedTime` |

    The 26th, `0x803AE8B2`, is a byte of the console's main thread stack
    (`sp_main`, `0x803AB950` to `0x803B3950`, `0x509E` below its top; the
    stacks' sizes in the sources end exactly at the frame buffers,
    `0x803B5000`). The port's main thread has the host's stack; "the main
    thread's stack byte" below says what the console keeps there and what
    the map answers.
  - **In another level** the console holds something else at those 25
    addresses: that level's room memory or files. The port cannot know
    what, and rcheevos gives up on an achievement for the session at the
    first failed read of one of its fixed addresses, which comes on the
    title screen, so a read that failed there would leave the 14
    achievements that read only these rows unsupported. So a member of
    such a record **reads 0 while its level is not loaded** (owner
    decision, 2026-12-21; `RA_OTHER_LEVEL` in the map is
    `PORT_RA_ABSENT_ZERO`). It is the first of two exceptions to the rule
    that a read the map cannot answer is never answered with zeros, and
    `AGENTS.md` names both. A byte no member covers still fails, and so
    does one that falls, where two places of the player's record overlap,
    on a part of the present record the map has no member for; with the
    game's `-ma` table no address of the set falls on such a part in any
    level. What the set compares these members with was not read, so
    whether any condition takes 0 for a meaning of its own is for
    RA-003's play-test to show. `PORT_RA_ABSENT_FAILS` in that one line
    restores the failed read.
  - **The alarm sound's pointer** (2026-12-21). `ptr_alarm_sfx`
    (`0x80030AC4`; the sources' comment is 8 bytes out, as `gasLeakSource`
    after it is 12 bytes) points at the record of the sound that plays the
    alarm, which has no N64 address here, and the set reads one byte of
    it. The owner had a session read the set's note for it in the owner's
    browser: the value tells whether the alarm is sounding, and on the
    console that byte of the pointer is `0x2F` while it is. That agrees
    with where the console's permanent memory ends (`0x802F6000`), where
    its sounds' records are. So the pointer reads as a stand-in,
    `0x802F0000`, while the game's own pointer is set, and as 0 while it
    is not: a word worked out from fixed storage, which the view now
    allows. Which record of that 64K the console uses is not known, so
    only the pointer's top half is the console's.
  - **The main thread's stack byte** (2026-12-21). The set's note for
    `0x803AE8B2`, read the same way as the alarm's, says only that it is
    above 0 in play and at times 0 there too, and warns against using it.
    The ROM's own code says why. The library starts a thread 16 bytes
    under the address it is given, which is 8 under the stack's top, so
    the byte is `0x5086` below the main thread's first frame. The frames
    that reach that deep are the texture decoders': `texLoad`'s is `0xFF8`
    bytes (its 4,000-byte buffer), and under it `texInflateZlib`,
    `texInflateNonZlib` and `texInflateHuffman` hold `0x2BA8`, `0x30A8`
    and `0x3078` each (the sizes their first instructions take from the
    stack pointer, at `0x7F0CBC18`, `0x7F0C6658`, `0x7F0C7DFC` and
    `0x7F0C91D0`). So the byte is whatever a decode left in one of their
    tables. Where `texLoad` runs from the draw path, `0x438` deep, the
    byte is in entry 553 of the Huffman decoder's frequency table, which
    that decoder writes only for an image with a colour table of more
    than 553 colours (it has one entry for each value a channel can
    take, 256 at most, or for each colour of the table, 2,047 at most);
    where it runs from deeper, as under a level's own loads, the byte
    falls in another part of a table. It is no state of the game, and
    the port cannot work it out: the value depends on how deep the
    console's stack was at each decode and on which texture came last,
    and the port decodes at other times (FORK-090).

    So the map answers it with a value that stands for it (owner
    decision, 2026-12-21, the second exception `AGENTS.md` names): **0
    until a level has been loaded, then 1** (`raMainStackByte`, a region
    of one byte; the bytes beside it are not answered). It does not go
    back to 0 when the player leaves the level, as the console's does
    not. Three limits. The console's byte is at times 0 in play, which
    this is not. The level is noticed when the byte is read, so a session
    that starts reading on the title screen after a level was played
    reads 0 until the next level. And the walk of the ROM's calls that
    found those frames follows no call through a pointer, so that nothing
    else reaches that depth is likely, not proved; no console or emulator
    was watched. How the three achievements use the byte was looked at
    once, in a local study build with temporary code that was not
    committed, and is not recorded here.
  - **Not covered:** any other address in the console's heap or its
    stacks.
  - rcheevos disables an achievement for the session when a read of one
    of its fixed addresses fails, but takes a failed read through a
    pointer as 0 and tries again next frame (`rc_client_peek`). So every
    fixed address in the map is answered always, and a guard slot past
    the level's count, which on the console holds whatever follows the
    array, reads as 0 here.
- **Coverage of the real set** (GoldenEye 007, the owner's report run,
  2026-12-20): **123 of 141 achievements supported**, up from none; 18 are
  not, 17 for a heap address and 1 for the alarm pointer alone (120 of the
  1,920 points listed). With the console's level memory in the map and
  its records reading 0 outside their level (report run, 2026-12-21) it
  was **137 of 141**: 14 more. With the alarm sound's pointer (the same
  day) it was **138 of 141**, and with the main thread's stack byte (the
  same day) it is **141 of 141**. The 21 achievements the client
  lists beyond the 141 are all supported. Supported means answered, not proved: 3 read a
  fixed `g_Props` slot and 2 more read guard slots by their index (10
  references; this line said "10 a guard slot" until RA-X64 counted
  them), which hold the same thing as on the console only while the
  fork's settings spawn nothing extra. Reinforcements above Original
  moves the props' numbers ("Validation (RA-X64)" below). No achievement
  had been earned in play when this was written.
- **Each tick** `src/boss.c` calls `portRaFrame(g_ClockTimer)` after
  `lvlTick()`: the set's logic runs once for each 60 Hz field the tick
  covered (at most 12), and the client only idles while the simulation is
  held or achievements are paused (RA-003, below). With no client the
  call is one test. It draws nothing and asks the GL driver nothing.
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
- **Logging in, until RA-004,** (the Account page has it since, on every
  input; the console's command stays) is the tilde console's `ra` command
  (`port/src/port_console.c`): `ra login <username>` then asks for the
  password on a line the console draws as stars and never prints, logs or
  keeps in its history (`portConAskSecret`, new; Esc or closing the console
  cancels); `ra logout` forgets the login; `ra` or `ra status` says where
  things stand. **Input deliberately unsupported:** this is keyboard only,
  and the console cannot type a backtick or a tilde (they close it) or a
  line over 120 characters. That is why the switch stayed off in releases
  until RA-004's account page gave every input a way; RA-005 turns it
  on.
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
  chain), for each achievement the references its logic reads through
  any chain, and each achievement's description as the site shows it,
  which names its level. It writes where the set looks, never what it compares or
  counts. It is the one file that reads rcheevos' internal records (the
  headers in its `src` folder), so it is compiled as rcheevos is, apart
  from the game's files, and the client never depends on those records: an
  rcheevos update that changes them fails only this file.
- **A run that is not a player's** (any of `GE_FRAMES`, `GE_WINDOW_HIDDEN`,
  `GE_BENCH`, `GE_INPUTPLAY`, `GE_SHOT` and the other harness variables
  listed in `port_ra_core.c`) never hashes the ROM, makes the client or
  sends anything, and `ra` says so.
- **The one exception is a study build's report run** (owner decision,
  2026-12-20, who allowed a session to run it): with
  `GE_RA_STUDY_REPORT=1` a study build starts the client in a hidden run,
  logs in with the stored login, writes `ra report`'s file a second after
  the set loads and logs `ge: ra: study report written`.
  `python scripts/port/ra_coverage.py --exe <study build>` runs it in a
  temporary folder, hidden and silent, with a copy of the owner's login
  file that it never reads or prints and deletes with the folder, and
  keeps the report in the checkout's ignored `build_win/ra-study`. It
  takes well under a minute. Since RA-003 the run loads the set in
  rcheevos' spectator mode, set before the set is asked for: rcheevos
  then starts no session and sends no ping, so the run no longer shows
  the owner as playing, and it can send no unlock whatever its frames
  meet (`ge: ra: met, not sent: <title>`). That is what lets it be run
  into a mission to time the set's logic: `--stage N` (`GE_STAGE`) and
  `--frames N` (`GE_RA_STUDY_FRAMES`, 60 by default) choose where and for
  how long, and the run logs `ge: ra: study: the set's logic: <frames>,
  mean, most`. It logs in and fetches the set, and nothing more.
- **`GE_RA_STUDY_PEEK="<address>:<bytes>,..."`** makes a study build log
  once a second what the map answers for each of RetroAchievements'
  addresses listed. It needs no login and reaches nothing, so it works in
  any hidden run; it is how a row is checked against the game in a known
  state.
- **`GE_RA_STUDY_ABSENT=<0 to 255>`** makes a study build answer a record
  of another level, which reads as zeros (`RA_OTHER_LEVEL`), with that
  byte instead for the run (`portRaStudyAbsentByte` in
  `port/src/port_ra_memory.c`, compiled only with `GE_RA_STUDY`). The
  console holds something else at those addresses, which this port
  cannot know; a mission run both ways shows whether an achievement's
  state rests on the zeros. The report run's log names each challenge
  that begins or is lost, and `ra_coverage.py` shows those lines.
- **The switches.** `GE_RETROACHIEVEMENTS` (default `OFF`) is refused for a
  browser, Xbox, Apple, comparison or lab tree. `GE_RA_TEST` (default `OFF`,
  needs the first) lets a build send its requests to `GE_RA_TEST_HOST` when
  that is an address on 127.0.0.1 and start the client in a hidden run; no
  release configures it, and `package_windows.py` and `package_linux.py`
  refuse a tree that has it. `worktree_build.py --define` builds a worktree
  with either ([FORK-102](FORK-102.md)).

**Play (RA-003), in a build with the switch on:**

- **Fair play** (`port/src/port_ra_fairplay.c`, pure) is the one list of
  what pauses achievements. They stay active with ADS, sprint, leaning,
  Suspend Points and the original game's cheat menu, and pause while any
  of these is on, the first giving the reason shown: a debug switch that
  changes play, Allow Noclip, Unlock All (the setting, or `GE_UNLOCKALL`
  over it), Enemy Boxes, Enemy X-Ray, Explosive Rounds, Ludicrous Sprint,
  Reinforcements (above Original, as set or in the mission as it was
  loaded; added 2026-12-23, below), ADS Aim Assist at Aimbot, and Reload
  Speed, Ammo Capacity and Ammo Pickups above Original (the same day,
  below).
  Decisions made here, for the owner to confirm:
  - Explosive Rounds pauses only at Explosive. Its Visual value draws the
    blast and hurts nothing, so it does not pause.
  - The debug switches are 33, each of which changes what happens in a
    mission or starts one another way than through the menus:
    `GE_CHEATS`, `GE_INVIS`, `GE_SPAWNXYZ`, `GE_SPAWNWEAPON`,
    `GE_SPAWNLOOK`, `GE_GOTO`, `GE_SEED`, `GE_NOAIGOV`, `GE_FORCEROOM`,
    `GE_ALLROOMS`, `GE_NOVISCRIPT`, `GE_STAGE`, `GE_STAGE_AFTER`,
    `GE_DIFF`, `GE_MENU`, `GE_MP`, `GE_KILLBOND`, `GE_PLAYKILL`,
    `GE_FIXEDTICK`, `GE_TICKMAXSTEP`, `GE_NOTICKCARRY`, `GE_AGRATE`,
    `GE_AIMLAG`, `GE_AIMISO`, `GE_ANIM_ZERO`, `GE_OBJTEST`,
    `GE_BENCH_WEAPON`, `GE_LOADTOUR`, `GE_REINFORCEMENTS_EVERY`,
    `GE_REINFORCEMENTS_FORCE`, `GE_UNWEDGE_OFF`, `GE_UNWEDGE_OLDB` and
    `GE_WALLFIX_OFF`. A switch that only draws, logs, measures or picks a
    renderer path is not on the list, and neither is `GE_TICKHZ` (the
    tick rate is a setting, and the set's logic runs once a 60 Hz field
    at any rate) or `GE_CONCMD` (the stand-in run's login uses it). The
    harness variables are `port_ra_core.c`'s list as before: with one of
    those there is no client at all.
  - A new fork setting or switch that changes play is added to this list
    with its menu name; `scripts/port/ra_fairplay.py` checks that each
    setting has a decision (2026-12-23, below).
- **What a pause is** (`port/src/port_ra_play.c`). The plan had the
  client in rcheevos' spectator mode with the set's logic still running.
  That would mark an achievement met during a pause as earned for the
  rest of the session without sending it, so it could not be earned
  again until the game was restarted. So while paused the client is in
  spectator mode, which sends nothing, **and the set's logic is not run
  at all** (the client only idles): nothing can be earned, counted or
  used up. When the pause ends spectator mode is lifted and the set's
  progress is reset (`rc_client_reset`): every achievement must see its
  conditions false before it can be earned, as after a load, and counts
  start again. The log says `ge: ra: achievements paused: <reason>` and
  `ge: ra: achievements active again; the set's progress starts afresh`,
  and `ra status` in the console says which holds and why.
  - A setting can be turned off and play goes on, except the five that hold
    for the mission (Reinforcements, Allow Noclip, the two ammo settings
    and Damage Cooldown, below). A debug switch holds for the whole run, so
    with one the client is put in spectator mode
    before the set is asked for; rcheevos then keeps the mode for the
    game, starts no session and sends no ping.
  - The fair-play look is a dozen setting reads and one test a tick, and the
    environment is read once.
- **Suspend Points.** Saving a point writes the set's progress beside it,
  in `<the point's file>.ra` (`portRaStateSaved`, called from
  `stateWrite` in `port/src/port_state.c`): rcheevos' own format with its
  own checksum, a few kilobytes, with no login in it. A point saved with
  no set loaded removes an older side file, so its load cannot find
  another point's progress. Loading a point (`portRaStateLoaded`, from
  `stateApply`) restores that progress, and resets the set's progress
  when the point has none or the file is not this set's or is damaged,
  so a count made after the save never carries into the state before
  it. The log says `ge: ra: suspend point loaded: the set's progress was
  restored` or `reset`. The 64-bit builds have no Suspend Points and so
  no hook. A slot's `.bak` copy of its earlier point, which the game
  never loads, has no progress of its own: a player who puts one back by
  hand gets the later point's progress with it.
- **Pop-ups** (`port/src/port_ra_toast.c`, pure: what is on screen at a
  given millisecond; `port/src/port_ra_game.c` draws it). Top right,
  under the Suspend Points notice's row, 210 units wide or the view's
  width less 16, drawn where `portStateRender` is and so over every
  screen. They start 24 units under the view's top, or 3 under the
  subtitle bar, an objective card or the NOCLIP label when one of those
  reaches lower that frame (`portRaToastTop`; the edge is
  `portHudTakeTopWideReserved` in `port/src/port_mission_clock.c`,
  [FORK-015](FORK-015.md)'s corner layout), so they move down for as
  long as one shows and never cover it. At first they sat at the fixed
  height, which an objective card (30 units tall, then the view's width
  less 48; less 16 and on the pop-ups' top line since FORK-147) and the
  subtitle bar also use: the owner's first play-test had a
  challenge on screen through all of Dam, where each objective's card
  would have drawn under it. They use the same font as the objective
  card (the Gothic bank through `portHudLabel`, so the Text Style
  applies) at sizes near the card's 0.8 and 0.75: the heading at 0.5,
  the title at 0.75 and the text at 0.6, not in the card's small
  capitals. They were 0.4, 0.56 and 0.42 in a box 190 units wide until
  the owner found all of it too small to read in play (2026-12-21). A
  title too long for the box is drawn smaller, down to 0.56, before it
  is cut: 18 of the real set's titles are over 38 characters and the
  longest is 55. The Suspend Points menu, while open, is still drawn
  under them.
  - one **pop-up** at a time from a queue of 8, each for its kind's time
    with a 0.2 s fade in and 0.4 s out: ACHIEVEMENT UNLOCKED (title,
    "N points - description", 7 s), CHALLENGE STARTED (the achievement's
    title and description, 7 s) and CHALLENGE ENDED (5 s), both below,
    RETROACHIEVEMENTS (the game and
    "name: N of M earned[, K not supported]" as the set loads, 5 s; a
    red one for a failed login, a refused request, a lost connection or
    the server's own notice, 6 s), GAME COMPLETED (8 s), ACHIEVEMENTS
    PAUSED (the reason and "Turn it off to earn achievements." or, for a
    switch, "Start the game without it to earn achievements.", 6 s;
    said again as each mission starts while the pause lasts),
    ACHIEVEMENTS ACTIVE (5 s), and NOT AWARDED (a study run, which can
    send nothing). CHALLENGE ENDED and ACHIEVEMENTS ACTIVE were 3 s
    until 2026-12-27: the owner found a lost challenge's notice gone too
    soon in play and asked for 5 s for both (the table `sMillis` in
    `port/src/port_ra_toast.c`; `test_ra_play.c` holds the two times
    and the 10 s a long text can stretch one to). The same number of
    triangles and draw calls, for two seconds longer; no benchmark.
    The same pop-up is not queued twice; a full queue
    gives up its oldest waiting pop-up that is not an unlock or
    completion, and drops the new one only when all that wait are.
  - **Long text gets the time to read it** (`portRaToastTime`): a
    pop-up with more than 60 characters of title and text stays 60 ms
    longer for each character past 60, up to twice its kind's time. An
    unlock with the real set's longest description, 108 characters,
    stays about 11 s.
  - **A pop-up's time is time it was drawn.** The draw hook's clock
    (`portRaToastDrawnMs`) adds the host clock's step each frame, a
    quarter of a second at most, so a level load or a stall takes
    nothing from a pop-up. A mission's last achievements are earned as
    it ends, and on the host's clock their 5 s ran partly behind the
    load: the owner could not read the pop-up that Dam's end brought.
    An unlock's time went from 5 s to 7 s with this.
  - **A description is kept whole and drawn on up to four lines**,
    split between words (`portRaToastWrap`, pure, with the game's
    measure, `portHudLabelSize`), and the panel grows a line at a time,
    from 25 units with no text to 67 with four lines. A line holds about
    50 characters. The first pop-ups kept 95 characters of a
    description and drew one line of about 45, then two: the owner could
    not read a challenge's 107. The layout (the lines and the title's
    size) is worked out when a pop-up comes up, or the box's width
    changes, and kept (`raLayOut` in `port_ra_game.c`), so a pop-up that
    stays measures no text.
  - the **progress line**, "12/20  title", for the one achievement
    rcheevos reports progress for, until rcheevos hides it;
  - the **challenges**: a small orange mark for each, up to four in a
    row above the pop-up, 7 units square in one dark panel 11 tall, with
    no text but the name of the control that opens them, each until its
    challenge ends. The name is drawn at 0.7 on the marks' centre line.
    They were 5 units and 0.45, the name sitting high, until the owner
    found the letter small and out of line (2026-12-21). The name has
    the same room on each side, about 4 units of panel between its
    letters and the panel's edge and between them and the first mark
    (`RA_MARK_LEAD`, `RA_MARK_GAP`): the gap to the mark had been a
    unit narrower than the margin, which the owner saw. **Left alone
    they dim** (owner request, the same day): whole for 3 s after a
    challenge shown here begins or ends, a mission starts or the cards
    close, then over 1 s to 25% opacity, panel, name and marks alike,
    where they stay (`marksAlpha` in `port_ra_toast.c`; the times and
    the 25% are the health and armour gauges', [FORK-013](FORK-013.md)).
    A challenge of another mission beginning or ending does not wake
    them. They and the progress line are cleared when the
    set's progress is reset or replaced, and rcheevos says afresh what
    is under way. A challenge is an achievement rcheevos reports as
    still open in this attempt, so it can stay for a whole mission. At
    first each was a line of text in a box, CHALLENGE and the title: in
    the owner's first play-test "From Russia With Love" stayed up
    through Dam and said nothing of what it was, and after an
    explanation was added the box was still in the way of play. So the
    text is in two pop-ups, the cards below and the console
    (`port_ra_play.c`):
    - CHALLENGE STARTED gives the title and the achievement's own
      description the first time the challenge is under way in a
      mission it is shown in, **once a session** for each achievement
      (`raChallengeBegan`, up to 32). One that begins in the menus or
      in another mission is explained as its mission starts
      (`raMissionBegan`). It is not once a mission: a mission is often
      tried several times, and the same explanation at each start would
      be noise.
    - CHALLENGE ENDED gives the title and "It cannot be earned in this
      attempt now." when a challenge is lost in a mission's play, once
      a mission for each (`raChallengeEnded`). Not when it is earned
      (its unlock says so), not when this file reset or replaced the
      set's progress (a pause's end, a Suspend Point), not when it ends
      as the mission does, not when it had no mark there, and **not
      when it ends before the mission's play has begun** (2026-12-26).
      The owner played Runway on Agent, saw CHALLENGE STARTED for its
      timed challenge and then CHALLENGE ENDED, with the challenge
      under way and its mark on screen. The log had `challenge began:`
      in the menus once the mission and its difficulty were chosen,
      `challenge lost:` in the mission's first frames, and `challenge
      began:` again as the opening shot's swirl ended. The mission's
      start explained the challenge, the end in the load was said, and
      the second beginning said nothing, an explanation being once a
      session. The player had lost nothing. So an end counts as a loss
      only once the view is the player's. `portRaGamePlaying`
      (`port/src/port_ra_game.c`, `port/include/port_ra_game.h`) is 1
      when the camera has left the overview, the fade and the swirl:
      `g_CameraMode` at `CAMERAMODE_FP` or any mode after it, a level's
      load leaving it at `CAMERAMODE_INTRO`. `port_ra_play.c` looks at
      it each tick before the set's logic runs and keeps the answer for
      the mission (`sPlayBegun`; a new mission and a Suspend Point's
      load clear it, and the next tick looks again). An end before
      that is logged and not said, and it does not use up the mission's
      one notice, so a loss later in play is still said. A press that
      skips the opening shot only brings that moment sooner. What is
      left unsaid: a challenge explained as its mission starts that
      ends in the load and does not begin again has no mark and no
      word. This rule's validation, at the end of the entry, has why a
      load ends a challenge: the game's own mission timer, and nothing
      the memory map answers.
    - `ra status` lists each as `ra: challenge under way: <title>`,
      with "(for another mission or difficulty: not shown here)" for
      one with no mark, and the log has `ge: ra: challenge began:`
      (with "(not shown: its description names another mission or
      difficulty)") and `challenge lost:` (with "(not said: the
      mission's play had not begun)" for an end before play).
    Neither pop-up has a sound. Since RA-004 both show the
    achievement's badge, as an unlock's pop-up and a card do.
  - **A challenge is shown only in its own mission** (owner request,
    2026-12-21; `port/src/port_ra_levels.c`, pure). rcheevos reports a
    challenge as under way while every condition holds but the ones
    that earn it, and the real set has one, for Depot, whose level is
    asked only by those: it is under way in every mission (the study
    below), and the owner did not want Depot's challenge on Dam. The
    set's logic is not ours to change and is not copied here, so the
    rule reads the achievement's description, which rcheevos gives at
    run time: 161 of the real set's 162 name one mission in the game's
    own words, and one, the server's own notice, names none. A
    challenge's mark, its cards and its two pop-ups are shown only
    while the mission being played is one its description names
    (`portRaLevelsNamed`: a whole word with its capital among the
    twenty solo missions' names, so "Train" and never "train" or
    "Trains"). "Surface" and "Bunker" are two missions each. One is
    picked by a number after the name (I, II, 1, 2) or an ordinal
    before it (first, second, 1st, 2nd); else by the same in the
    achievement's title; else it is the first of the two, as the set
    writes it ("The two Surfaces and the two Bunkers told apart",
    below, has the set's four forms; until 2026-12-26 the name alone
    was both missions). One that names none is shown everywhere.
    `portRaGameLevel` in `port_ra_game.c` gives the mission from the
    game's level number; a multiplayer level is none. The rule decides
    what is drawn and said and nothing else: every challenge is still
    under way for rcheevos, an unlock is shown wherever it is earned,
    and up to 16 are kept so those of other missions do not use up the
    four marks. **Its limit:** it matches words. A description that
    used a mission's name, capital and all, for something else would
    hide its challenge in other missions; none of the real set's does.
    And an achievement of the second Surface or Bunker whose
    description and title both gave the name alone would be read as the
    first's, and its challenge hidden in its own mission; none of the
    real set's does that either.
  - **And only at its own difficulty** (owner request
    after the third play-test: Depot's challenge, whose description
    says 00 Agent, showed in Depot on Agent). The same file reads the
    difficulty a description names (`portRaDifficultyNamed`: "00
    Agent", "Secret Agent", "007", or "Agent" alone, whole words as the
    game writes them). Of the real set's 162 descriptions 56 name
    Agent, 42 00 Agent, 27 Secret Agent, 20 007 and 17 none; none
    names two, and none says "or higher". A challenge is shown at the
    difficulty named and at no other (`portRaDifficultyShows`;
    `portRaGameDifficulty` gives the game's own number). **Why not
    harder ones too:** the set earns an achievement only at its own
    difficulty. The owner finished Runway on Secret Agent (2026-12-21)
    and was given Secret Agent's achievement and not Agent's, and
    accepted that. Until then the rule had shown a challenge at every
    harder difficulty as well, since a description does not say and the
    set's logic is not read for this. It rests on that one mission: a
    challenge the set would earn at a harder difficulty is not shown
    there, though it is still earned.
  - **Achievement Challenges** (owner request, 2026-12-21) is a control
    that opens the marks into cards and closes them: one card for each
    challenge shown, laid out as a pop-up is, with CHALLENGE, the title
    and the description on up to four lines. They close on a second
    press, after 10 s (longer for long descriptions, up to 20 s,
    `PORT_RA_TOAST_CARDS_MS`), or when no challenge is left to show.
    Pop-ups queue under them as under the marks.
    - **The action** is `achievement_challenges`, the last of the
      port's actions (`PORTACT_RA_CHALLENGES` in `port/src/joy_port.c`,
      its controller name in `port/src/input_pc.c`), with the row
      **Achievement Challenges** at the end of every device's Controls
      list in both menus (`sBindsAllExtra` in
      `port/src/port_watchpages.c`). All three are compiled only with
      `GE_RETROACHIEVEMENTS`, so a build without it has 44 actions as
      before and no row.
    - **Defaults:** H on the keyboard, free on the shipped layout, and
      the left shoulder (L1 / LB / L) on the three Standard controller
      layouts of `tools/gamecontrollerdefault.txt`, which bound nothing
      in play there since [FORK-133](FORK-133.md). It is still the
      watch's previous page and, for a pad switched to N64 mode, the
      N64's L. The Pro layouts and the N64 pads' use that button for
      something else and bind nothing to this. A build without
      achievements passes over the key in the file (one test in
      `inputLoadLayouts`), so the left shoulder does nothing in play
      there, as before. A pad whose bindings were saved to `midas.ini`
      keeps them: there the row is bound once in Controls.
    - **The control's name** is drawn in orange beside the marks, and
      the first card's heading is "CHALLENGE (H to close)": the key's
      name while the keyboard is in use and the pad's own name for its
      button while player 1's pad is (`portInputP1PromptDevice`, the
      mission hints' rule; `raChallengesControl`, asked twice a second,
      not each frame). With nothing bound on the device in use there
      is no name, and the marks are as before.
    - **In the corner's row** ([FORK-147](FORK-147.md), 2026-12-26):
      the marks' panel is no longer at the top of the pop-ups' column. It
      is in the row above it, on the Mission Status Mark's centre line,
      ending at the view's right margin, or 4 units (`RA_MARK_BESIDE`)
      left of that mark while it is in its corner. The pop-ups start on
      their own top line whether or not there are marks. The owner chose
      this as part of one grid for the top right. `raChallenges` takes
      the corner's box, the mark's share of it and the state from
      `portHudTakeMissionMark`; in a frame with no gameplay HUD the panel
      heads the column as before, and open as cards the challenges are in
      the column.
    - **They hide with the game's HUD messages** (owner decision,
      2026-12-26): while the game has those off, as it does for the
      health display after a hit, the marks are not drawn, as the
      Mission Status Mark and the ammo are not
      (`portHudCornerRowShown`). They had stayed, alone in the corner.
      The pop-ups and the open cards still show, and the control still
      opens the cards.
    - **HUD Layout Wide** (the same change): the whole column, with the
      row, is drawn at the window's right edge (`PORT_HUD_ANCHOR_RIGHT`
      round `portRaToastRender`'s draws); it had stayed in the 4:3 area.
      A badge is drawn by the game's own image call, which the ammo's
      icons use under the same anchor; it was not seen there.
    - **It acts only in a mission** (`portRaPlayFrames` takes the press
      every tick and drops one made in the menus), and only while a
      challenge is shown; a press with none opens nothing later.
    - **Inputs.** Keyboard: H, or any key or mouse button bound on the
      row. Controller: the left shoulder on a Standard layout, any
      button bound on the row otherwise, an N64 pad included. Browser
      touch: none, deliberately, since the browser build cannot be
      built with achievements (`CMakeLists.txt` refuses it); if that
      changes it needs an overlay control. The cards hold no input and
      stop nothing, and what they say is also in CHALLENGE STARTED and
      `ra status`, so a device with nothing bound loses no information
      it cannot get.
  - Text is the set's, as printable ASCII (`portRaToastAscii`:
    typographic quotes, dashes and the ellipsis written plainly, any
    other character as `?`); a title, and a description's fourth line,
    is cut to the panel's width by `portHudLabel`.
    A pop-up or a card for an achievement has its badge at its left,
    the text starting beside it (RA-004, below); one whose badge is not
    ready has its text from the left edge, as before.
  - **The server's own notices.** The server puts its warnings in a set
    as achievements numbered from 101,000,001, which rcheevos raises as
    earned and never sends. With the real set every session gets
    "Warning: Unknown Emulator" until RetroAchievements has this
    client's User-Agent on its list (RA-005). They are shown as a red
    RETROACHIEVEMENTS notice with no sound and logged as `ge: ra: server
    warning: <title>`, never as an unlock.
  - **Triangles and draw calls** (not benchmarked: a fixed number of
    triangles through an existing path). Nothing is drawn, and the hook
    is one test, unless something is on screen. A pop-up is two fill
    rectangles (`portHudPanel`) and two to six lines of text
    (`portHudLabel`, the game's text path: a textured rectangle a
    character); the progress line two rectangles and one line; the
    challenges' marks one rectangle, one for each mark and the
    control's name (a character or two, up to 23). A pop-up with every
    line full is about 270 characters, so about 544 triangles; at
    FORK-111's 155 ns a triangle that is about 84 microseconds a frame
    for the seconds it shows. The real set's longest, about 150
    characters, is about 47. With the progress line and four marks the
    most is near 0.1 ms. The first pop-ups, two lines of 45, were about
    35. A challenge open as a card costs what a pop-up does, for the
    10 to 20 s it is open: four full cards and a full pop-up, the most
    there can be, would be about 0.42 ms a frame, and the real set's
    one Depot card about 0.05. Achievement Pop-ups at Off and Challenge
    Marks at Off (RA-004's page, below) draw none; so does logging out,
    or a build without the switch.
  - **Input:** a pop-up is a notice. It takes no input, holds none and
    stops nothing, on any of the four inputs. The challenges' cards
    have the one control above.
- **The sound** is one of the ROM's, the chime of a key being picked up
  (`KEYCARD_SFX`, `RA_UNLOCK_SFX` in `port_ra_game.c`, through
  `sndPlaySfx` as a pickup plays it), for an unlock and for completion.
  It was the lift's bell (`TRAIN_SLIDE_DOOR_SLIDE_SFX`) until the owner
  heard it in play and asked for the chime (2026-12-21). The game plays
  the same chime for a key and for any pickup with no sound of its own,
  so an achievement earned by picking something up plays it twice, once
  for the pickup and once as its pop-up comes up. It plays as the pop-up
  comes up and not as the achievement is earned (`portRaPlayView`,
  `portRaToastRings`): a mission's end can earn several in one frame,
  and a capture of two earned together had both of the bells in one
  moment, so each sounds with its own pop-up, 7 s apart, and one that
  waits behind another notice sounds when its turn comes. A notice has
  no sound. Measured, not heard: in captures of a hidden run
  (`GE_AUDIO_CAPTURE`, `ra sound` given at the first frame), each
  compared sample for sample with a run that plays nothing, the chime
  is about 0.3 s long and the bell about 1.2 s, and their loudest fifth
  of a second has an RMS of 2,150 and 1,900 of 32,768.
- **`ra sound [number]`** in the console plays the unlock's sound, or
  the ROM's sound of that number (0 to 255, the numbers of `SFX_ID` in
  `src/bondconstants.h`), so the owner can choose one by ear without
  waiting for an unlock (`portRaPlaySoundCommand` in `port_ra_play.c`,
  `portRaGameSoundPreview` in `port_ra_game.c`). It needs no login and
  starts no client. Some of the ROM's sounds loop, so each use stops the
  sound the one before started. Keyboard only, as the console is.
- **`ra music [number]`** plays one of the ROM's music tracks (1 to 62,
  the numbers of `MUSIC_TRACKS` in `src/bondconstants.h`), so the owner
  can hear whether a short cue would suit an unlock in place of the
  chime; no number, or 0, stops it (`portRaPlayMusicCommand`,
  `portRaGameMusicPreview`). The game has three music players, and in a
  mission all three are the level's: its music, its background track,
  and a small one for the watch, the alarm track and the death sting.
  A track that fits the small player's buffer plays there, over what is
  playing, as a cue for an unlock would; a longer one takes the main
  player and replaces the music until the game next starts some. The
  game's own `musicTrackNPlay` does not check a track against its
  player's buffer, since it only gives each player the tracks made for
  it, so `portMusicTrackFits` in `src/music.c` does (the buffers are
  6,344, 2,000 and 4,000 bytes). A track is a note sequence played from
  its start: a part from the middle of one cannot be played. **No cue
  is used for an unlock.** The owner tried the tracks (2026-12-21) and
  none suited, the guitar slide included, so the chime stays and a
  music cue is deferred. The owner's idea for later is a few notes of
  the Bond music as a strum or chime; no track is that, so it would be
  a short sequence of its own played on the ROM's instruments, and it
  would share the small player with the mission's own music code.
- **`GE_CONCMD_FRAME=<n>`** puts a hidden run's `GE_CONCMD` off until n
  frames have been rendered (`conEnvHarness` in
  `port/src/port_console.c`): a command given at the first frame runs
  before the title's music starts, which a capture of `ra music` could
  not be compared with.
- **Rich presence** is rcheevos' own: it evaluates the set's script from
  the memory map and sends the line with its ping (first 30 s after the
  set loads, then every two minutes, and none while no frame has run).
  The game adds only two things: `ge: ra: rich presence: the set has a
  script` or `none` as the set loads, and the line itself in `ra
  status`. The line is not logged.
- **What the set's logic costs** is counted by the client itself (the
  host clock around each tick's frames) and given by `ra status` and by
  a study run's log line. With the real set, all 141 achievements active
  (a study run applies no unlocks), hidden, on the 32-bit Windows build
  on this laptop: **84 microseconds a 60 Hz frame in a mission** (Dam,
  1,847 frames: mean 83.6, most 343; Control, 1,846 frames: mean 86.3,
  most 452) and 81 on the title screen (58 frames, most 176). That is
  0.5% of a 16.7 ms frame, on the game thread; a player who has earned
  some has fewer active and pays less. The plan asked for a profiled
  smoke run; this is the client's own count instead, since a smoke
  route is a harness run and a harness run never has a client.

**Menus (RA-004), in a build with the switch on:**

- **The Achievements page** is the fifth row of the Options folder's own
  list, after Gameplay, Control, Audio Visual and Iron Sights (which moved
  there the same day, [FORK-044](FORK-044.md)) and above Get Enhanced
  Fonts and Get HD Textures while those show (`portOptionsExtraRows`,
  `src/game/front.c`), and Gameplay > Achievements on the watch
  (`sGameplay`, `port/src/port_watchpages.c`): Account, Achievement List,
  and three settings, each in `[display]` of `midas.ini` and read by
  `port_ra_game.c`. A build without the switch has none of the rows, the
  pages or the keys.
  - **Moved on 2026-12-23 (owner decision).** It was built as a seventh
    subsection of Gameplay > Iron Sights in both menus; the owner asked
    for it at the Options screen's top level, first as the last item and
    then, the same day, above the two Get rows: those come and go with
    what is installed, so above them its row keeps its place and its
    number. It is the one fork page there (`AGENTS.md`, "Iron Sights
    settings"). The watch's face has nine slots, all used, and a tenth
    row would make it scroll,
    so the watch has the page one level down, as the last page of
    Gameplay, which is two levels higher than it was. The page's tables
    keep their names (`port_sheet_rows_is_achievements`,
    `sIsAchievements`), which is how
    `scripts/port/settings_placement.py` knows its keys are the fork's;
    the keys and their `midas.ini` section are unchanged.
  - **Achievement Pop-ups** (`achievement_popups`, default 2 All): Unlocks
    Only (1) leaves out the login summary, the challenges' two pop-ups and
    the progress line; Off (0) shows none, a server error and the
    fair-play notice included, which the Account page still says.
  - **Challenge Marks** (`achievement_marks`, default on): the marks for
    challenges under way and the cards they open into. Off, the
    Achievement Challenges control opens nothing.
  - **Unlock Sound** (`achievement_sound`, default on): the chime. It
    rings with the pop-ups off too: an unlock then holds its place in the
    queue for 1.2 s, unseen, so several earned together still ring one
    after another.
  - The page ends with Reset This Page, and System > Reset Settings has
    its section (`PORT_RESET_IS_ACHIEVEMENTS`,
    `port/src/port_settings_reset.c`; `scripts/port/settings_reset.py`
    knows the page). Reset All Iron Sights is that page's six subsections
    and, since the move, no longer takes these three settings with it;
    Reset Everything still does. The login is not a setting and no reset
    touches it.
    The three keys are left out of the comparison builds' all-settings
    profile (`scripts/port/lp64_equiv_profile.py`): such a build never
    compiles the rows.
- **The Account page** says where things stand, in up to seven lines
  (`portRaPagesAccount`, `port/src/port_ra_pages.c`, pure): not logged in
  and why to, the last login's failure in the server's words, logging in,
  or who is logged in, the game, how many are earned and their points, how
  many this build cannot earn, and whether achievements are active (in
  casual mode) or paused for fair play and by what. It never offers
  another mode. A run that has no client (a harness run) and a machine
  without libcurl say so.
  - **In the Options folder** it has two buttons. **Log In** (Change
    Player while logged in) opens the keyboard below for the username,
    which starts as the stored one and is refused, with the keyboard up
    again, unless it can be a username; then for the password, masked;
    then sends the login (`portRaMenuLogin`, `port/src/port_ra_menu.c`).
    The keyboard's field and the folder's copy are wiped as the request
    goes, and BACK at either step sends nothing. The button is dimmed
    while a request is out or the run cannot log in. **Log Out** asks
    Yes or No, forgets the stored login and is dimmed while logged out.
  - **On the watch** it shows the same state in shorter words (the
    watch's lines are 29 characters: the longest username, count and
    reason still end within its seven rows) and has **Log Out**, pressed
    twice (it reads Confirm Log Out after the first press, as the
    downloads' Remove does). The watch has no keyboard, so it does not
    log in: logged out, it says to log in from the main menu's options.
    The owner confirmed this on 2026-12-22.
  - The tilde console's `ra login`, `ra logout` and `ra status` stay, now
    in `port/src/port_ra_console.c` (moved out of the client, which
    passed the standards' length).
- **The keyboard** is the folder's own on-screen keyboard
  (`portOskOpen`), which held 21 characters of A-Z, 0-9, space and three
  marks, unmasked, in the small font. A login opens its extended form
  (`portOskOpenExt`, under the switch; the name keyboard is unchanged):
  - a field of up to 127 characters, shown from its end when it is longer
    than the field;
  - a fifth wide button, **SYM**, between CAPS and BACK, that changes the
    letters for the 32 marks (`portRaPagesKey`), so every printable ASCII
    character is on a key, with CAPS giving a letter's small form;
  - **the keys in the frontend font**, since a password's letters differ
    by case, which the small font cannot show, and its `@` is not legible
    there. The panel is four rows of 15 units for the name keyboard's 11.
  - **a masked field** for the password: a star for each character. The
    one last picked from the grid shows plain for a second, so a player
    with a pad can see what was picked; a character typed on a real
    keyboard is never shown.
  - **a key's name in the title's place** while the selector is on one of
    four keys the game's fonts draw like another: DOUBLE QUOTE (drawn as
    an apostrophe), APOSTROPHE, BACKTICK and BACKSLASH (drawn as a
    cross). The Enhanced fonts were not looked at.
  - With a real keyboard, TYPE WITH KEYBOARD takes any printable
    character (the name keyboard still refuses `|`, `<` and a leading
    `#`), Enter is OK and Esc is BACK. Since [FORK-142](FORK-142.md)
    typing starts by itself when the keyboard was opened with a key or a
    mouse click, and a paste is taken.
- **View on RetroAchievements** (the owner's request, 2026-12-22) is a
  row of the Achievements page in both menus, above Reset This Page. A
  press asks the system's browser (`SDL_OpenURL`) for the loaded game's
  page on RetroAchievements' site, `https://retroachievements.org/game/`
  and the game's number, which the loaded set gives
  (`rc_client_get_game_info`); no number is written in the game, as the
  plan requires. The address holds nothing else: no username and no
  token. That page is public, and shows what a player has earned when
  they are signed in to the site in that browser; the site's page for
  one player's unlocks in a game (`/user/<name>/game/<id>/compare`)
  needs that sign-in as well, so it would show nothing more and would
  put the name in an address.
  - The row then says what came of the press: "Opened in your browser",
    "No browser could be opened", or, with no set loaded (logged out, or
    still loading), "Log in to see the game's page", when no browser is
    asked. Opening the page again puts "View on RetroAchievements" back.
  - `port/src/port_ra_pages.c` makes the address (pure),
    `port_ra_menu.c` the row's words and its press, and
    `port/src/port_ra_site.c` (new, the client's only file that includes
    SDL) asks the browser, and refuses any address that is not a page of
    that site. A successful press logs `ge: ra: opened <address>`.
  - **Platforms:** Windows, Linux and macOS, wherever SDL can ask a
    browser. An Apple TV build has no such row (`GE_TVOS`), as What's
    New's link has none there; a build with no window opens nothing; the
    browser build cannot have achievements yet. On a Steam Deck in
    Gaming Mode whether a browser comes is SDL's and Steam's to say, and
    was not tried.
- **An achievement's title opens its page on the site** (the owner's
  request, 2026-12-23). On a group's page in the Options folder each
  achievement's title takes the cursor, where its lines were text only;
  a press asks the system's browser for
  `https://retroachievements.org/achievement/` and the achievement's
  number, which the loaded set gives, with no username and no token.
  That page is public, and shows a player signed in to the site whether
  they have earned it.
  - Under the cursor, a title that was pressed reads "Opened in your
    browser" or "No browser could be opened" in place of its words;
    moving the cursor to another title, or the page being laid out
    again, puts the title back. The help line is "Opens this
    achievement's page on retroachievements.org in your browser."
  - **Inputs:** a title is an ordinary row of the folder. The keyboard's
    and the controller's up and down move from title to title, passing
    the description lines, and Enter or A presses; the mouse presses the
    title's words, not its badge or its description. The page's Next,
    Previous and Back are as before.
  - **Platforms:** as the row above: where no browser can be asked (an
    Apple TV, a build with no window; `portRaSiteCanOpen`) the titles
    stay text and nothing can be pressed.
  - **The watch's list is not linked**, deliberately for now: its rows
    are the watch's fixed text rows, which take no cursor, and it is
    read in a mission, where a browser coming up over the game is least
    wanted. The watch's Achievements page keeps View on
    RetroAchievements.
  - `port_ra_pages.c` makes the address (`portRaPagesAchievementUrl`,
    pure) and `port_ra_menu.c` says which lines are links, takes the
    press and keeps what came of it (`portRaMenuListLineLink`, `...Open`,
    `...Says`); the same `port_ra_site.c` asks the browser. In
    `src/game/front.c` such a title is an About row numbered from 2
    (`PORT_SHEET_RA_ITEM`; `portSheetRaLine` gives its line), so it
    takes the cursor and a press as About does, and the page's inks and
    badges ask `portSheetRaLine` where they asked for a text row.
  - No triangle or draw call is added: the row under the cursor has the
    folder's usual highlight bar. Nothing was timed.
  - **Input:** a row pressed like About / Build Info in the folder (A,
    Enter or a click) and like What's New's Full List on GitHub on the
    watch (Select). Nothing else to adjust, scroll or cancel.
- **The Achievement List in the Options folder** is an index: a line
  with the totals ("12 of 141 earned (8.5%), 60 of 990 points."), then a
  row for each group that holds an achievement, which opens that group's
  page.
  - **The share earned** follows each "x of n earned", to one decimal
    (the owner's request, 2026-12-22; `portRaPagesEarned`, whole-number
    arithmetic): on the index's totals, on a mission's or General's page
    and on the Account page in both menus. It is 100.0% only when every
    one is earned and 0.0% only when none is, and a count of none has no
    share. Totals longer than the folder's line of 44 characters are a
    sentence each on two lines (`portRaPagesTotals`). The index's rows
    ("Dam, 2 of 7"), the first line of the watch's list ("This mission:
    1 of 3 earned.", which would run past the watch's 29 characters) and
    the login's pop-up have none.
  - **The groups**, in the index's order (`PORT_RA_GROUP_...`,
    `port_ra_pages.c`, pure): Earned ("Earned (12)"); Challenges Under
    Way and Almost There, rcheevos' own two groups of those still to
    earn; one for each of the twenty missions whose name a description
    holds ("Dam, 2 of 7", the count its earned; `port_ra_levels.c`, the
    reading the watch's list and the challenge cards use, so one that
    names two missions is under both, and one that gives "Surface" or
    "Bunker" alone is under the first of the two unless its title
    numbers it); General, those that name none;
    and Cannot Be Earned Here, those this build cannot work out. A group
    with nothing in it has no row, so the index is two screens at most.
  - **A group's page** is titled with the group's name and starts with a
    line of its count ("2 of 7 earned (28.6%)."), then its achievements, those
    still to earn first and the earned after: each one's title and
    points, its description under it, and its badge beside them, 32 units
    a side and centred on the entry's first two rows
    (`PORT_SHEET_RA_BADGE`; 69 pixels at 720p for a picture of 64), with
    the text 40 units in (`PORT_SHEET_RA_INDENT`). Rows are 20 apart, so
    two short entries' badges are 8 apart; at 36 units, the size first
    built, they were 4 apart, which the owner saw as touching
    (2026-12-23). Every entry takes two rows
    at least, so an earned one shows its description too, with its title
    drawn dim; one not yet earned has its badge drawn dark. The text is
    37 characters a line beside the badge. Thirteen rows a screen, four
    to six entries, turned with the folder's Next and Previous tabs; an
    entry that fits a screen is never split over two.
  - The index and the open page are laid out again when the client's
    state changes (a login, a load, an unlock) or another group is
    opened, not while they are drawn. Logged out, the index says to log
    in on the Account page and has no rows.
  - **This replaced the list as first built** (commit `145df7b3`, the
    same day): every achievement on one run of screens under rcheevos'
    headings, the earned last and on a line each, with a badge of 16
    units. The owner's first look (2026-12-22) found only locked ones:
    with the real set the earned sat about 35 screens of Next away. The
    owner asked for a page for each kind and larger badges, and chose
    the two-row badge over a three-row one (56 units, which would
    stretch a 64-pixel picture 1.9 to 2.8 times). How the real set
    divides among the missions is not known here: it has not been
    listed from this work, and an achievement whose wording names no
    mission is under General. The folder still holds 1,024 rows under
    the switch (`PORT_SHEET_ROWS_MAX`, 80 otherwise), which a page of
    every achievement earned would need about 450 of.
- **The Achievement List on the watch** is the mission being played:
  the achievements whose description names it (`port_ra_levels.c`), or,
  outside a solo mission, those that name none; those still to earn
  first, with their descriptions, then the earned on a line each. Seven
  rows a screen with Next (which says "1 of 3") and Previous, and no
  badges: the watch's rows are text. It says "Every achievement is
  listed in the main menu's options." The whole set on the watch would
  be far more screens than the 35 or so the folder's single list came
  to, at seven rows of 29 characters; the owner confirmed the mission's
  list on 2026-12-22, and it was left as it is when the folder's list
  was divided into groups.
- **Badges** are RetroAchievements' own pictures, one for each
  achievement, shown in an unlock's pop-up, a challenge's pop-up and
  card (20 units a side), and beside each entry of a group's page in
  the folder's list (32 units).
  - **Fetched and kept** by `port/src/port_ra_badges.c`: when a set has
    loaded, each achievement's badge is looked for in
    `Data/RetroAchievements/Badges/<name>.png`, and one not there is
    asked for at the address the set gives for it
    (`rc_client_achievement_get_image_url`), four requests at a time
    through `port_http_async`, with the client's own User-Agent. An
    address is used only over https (a test build also takes its test
    host), a name only of letters, digits, `_` and `-`
    (`port/src/port_ra_badge_rules.c`, pure), and a file only when it
    decodes: what is not a picture, or is over 256 KB, is not kept. One
    that fails is asked for twice a run and then left out, as text
    alone. The log says `ge: ra: badges: N to make ready` and `N of M
    ready`, and names one that could not be fetched or decoded.
  - **Only the earned picture is fetched**: an achievement not yet
    earned shows the same picture drawn dark (88 of 255), in the list
    only. RetroAchievements' own locked picture, a grey one, would be a
    second request and a second file for each. The owner confirmed this
    on 2026-12-22.
  - **Decoded** by the fonts' PNG decoder (`port/fast3d/png_decode.cpp`),
    asked through a new entry, `png_decode::rgba_any`, for the forms a
    badge may come in: 8-bit RGB and RGBA as before, and now 8-bit grey,
    grey with alpha, and a palette of 1, 2, 4 or 8 bits with its
    transparency. The fonts' and textures' own entry (`rgba`) takes what
    it did. 16-bit samples and interlaced files are refused, and so is a
    header that claims more than 1,024 a side, before any room is made
    for it (`port/src/port_ra_badge_png.cpp`). The picture is sampled to
    64 by 64 RGBA16 (`portRaBadgeTexels`). **Not verified:** which of
    those forms RetroAchievements' own badges come in; no request has
    gone to it from this work.
  - **Load before play.** Reading a file, decoding and storing a picture
    happen only in the menus (at most eight a tick) and in a stage's
    hidden warm-up frames, never in play: a badge that arrives while a
    mission is played waits for the next load, and its pop-up shows text
    alone until then. In a stage's warm-up frames each badge the mission
    can show is drawn once, clear and two units square
    (`portRaBadgesWarm`, `port/src/port_ra_badge_draw.c`), so the
    renderer takes its texture then: the badges of achievements not yet
    earned whose description names that mission or none, and of any
    pop-up still up or waiting (`portRaToastHolds`), since three earned
    at a mission's end are 21 s of pop-ups and the next mission can load
    under them. In play only a badge drawn in those frames is shown.
  - **Drawn** as two textured rectangles: a 64 by 64 RGBA16 picture is
    8 KB and one load of the console's texture memory holds 4 KB, which
    the renderer keeps to, so each badge is kept as two images of 64 by
    32, its lower half and its upper. As one image it drew its lower
    half twice, which the first capture with a picture that is not the
    same in both halves showed.
  - **Triangles and draw calls** (not benchmarked: a fixed number of
    triangles through an existing path, `texSelect` and
    `display_image_at_position`). A badge on screen is 4 triangles and 2
    draw calls, and nothing is drawn while none is shown. A pop-up or a
    card adds one badge to its own count above; four cards and a pop-up,
    the most play can show, add 20 triangles and 10 draw calls, about 3
    microseconds at FORK-111's 155 ns a triangle. A screen of a group's
    page in the folder's list has at most six, 24 triangles and 12 draw
    calls, as the single list's screen had; each covers four times the
    area it did at 16 units (32 by 32 against 16 by 16), in a menu,
    where nothing else is drawn but the folder. The warm-up frames draw each due
    badge once (at most 64 a frame, 192 over the three). Achievement
    Pop-ups at Off and Challenge Marks at Off draw none in play; the
    list has no setting, and draws none unless it is open.
  - **Memory:** 8,224 bytes a badge in the game's high memory, a block of
    32 at a time (263,168 bytes), never given back: 1.3 MB for the real
    set's 141, and room for 256. The renderer holds each as two textures
    of 64 by 32 once drawn.
- **Input:**
  - *The Achievements page, the Account page and the list in the
    Options folder* are sheets like the folder's others. Keyboard and
    gamepad: the stick, the D-pad or the arrow keys move the crosshair, A
    or Enter presses the row, button or tab under it, left and right
    change a setting, and B or Esc goes back a screen and then out. A
    row of the list's index is pressed like any row that opens a page,
    and B, Esc or Previous on a group's first screen goes back to the
    index. A page's screens turn with the folder's Next tab, pointed at
    and pressed (the crosshair stays on it, so each further press turns
    another), and back with Previous or B. Mouse: the crosshair and a
    click. The Yes/No of Log Out takes each as the downloads' Remove
    does.
  - *The keyboard:* the stick or the D-pad moves the selector and A
    picks a key, B is BACK; a mouse click picks a key; a real keyboard
    types, by itself when the keyboard was opened with a key or a click
    and otherwise after TYPE WITH KEYBOARD, and pastes
    ([FORK-142](FORK-142.md)). Every printable character is on a
    key, so no login needs a real keyboard.
  - *The watch's pages:* the watch's own up, down, Select and Back;
    Log Out is pressed twice.
  - **Browser touch: deliberately unsupported** (owner confirmed,
    2026-12-22). The browser build
    cannot be built with achievements (`CMakeLists.txt` refuses it), so
    none of these screens exists there. When it can, the keyboard's SYM
    and masked field need `web/src/touch-text.tsx`'s field, which edits
    the name keyboard only (`portOskWebAppend` still refuses `|` and
    `<`), and the list needs nothing more than the folder's pages have.
  - **Not tried on a controller or by hand:** every picture below came
    from a hidden run that put the page or the keyboard up by a harness
    switch. Moving the selector, picking keys, the masked field's second
    of plain text, the Yes/No and the watch's two presses are held by
    reading the code and by the harnesses' cases, and are the owner's
    play-test.

**Hooks in files other work shares:** `src/boss.c` (four lines after
`lvlTick()`, and six beside `portStateRender` for the pop-ups, under
`GE_RETROACHIEVEMENTS`), `port/src/port_mission_clock.c` (the edge the
pop-ups start below, compiled always: one assignment a HUD frame),
`src/music.c` and `music.h` (`portMusicTrackFits`, compiled always and
called only by `ra music`),
`port/src/joy_port.c`, `port/src/input_pc.c` and
`port/src/port_watchpages.c` (the Achievement Challenges action, its
controller name and its Controls row, each under the switch; and one
test in `input_pc.c`'s layout reader, compiled without the switch, that
passes over the action's key), `tools/gamecontrollerdefault.txt`
(upstream's file: `achievement_challenges=leftshoulder` on the three
Standard lines, and its header says so),
`port/src/port_mission_hints.c`'s rule for which device's names to
show, used and not changed,
`port/src/port_state.c` (the set's progress
beside a Suspend Point: six lines in `stateWrite` and eight in
`stateApply`, under the same), `port/src/romdata.c` (four lines
where the image is accepted, under the same), `port/src/port_console.c` and
`port_console.h` (the secret line, compiled always and unused without the
switch; the `ra` command and its help line under the switch),
`port/fast3d/enhanced_fonts_download.h` and `enhanced_fonts_http.cpp` (the
request transport), `CMakeLists.txt`, `.gitignore` (`port/third_party` is
tracked), `.bright-builds-rules-checks.tsv` (the vendored folder's length
exception) and `tools/THIRD_PARTY_NOTICES.txt` (rcheevos' licence, marked
as in no release yet). RA-004 added: `src/game/front.c` (about 390 lines
under the switch: four sheet kinds with their rows, titles, page labels
and harness letters `GE_MENU=zy`, `zn`, `zl` and, for the group
`GE_RAGROUP` numbers, `zk`; the index's rows, which are page rows
numbered past the last page (`PORT_SHEET_COUNT` plus the group), and
their press, label and help line; the View on RetroAchievements row,
an About row numbered 1, with its label, help line and press; an
achievement's title that opens its page, an About row numbered from 2
(`portSheetRaLine`); and, in
every build, a row table's number now carried to an About row that has
one; the login's two steps;
the keyboard's extended form; the list's badges and inks; `GE_OSK=user`,
`password` or `symbols` over the Account page for a picture. Compiled
without the switch: the four kinds' names in the sheet enum, the
keyboard's font macros, which now ask `PORT_OSK_SMALL`, the same test as
before while no login keyboard is up, and one change to every download
page, the blank row above the buttons, now left out of a page that has
no button, which only the Achievement List's two are), `port/src/port_watchpages.c`
and `port_watchpages.h` (three pages after What's New, their rows,
labels and actions under the switch; **the page numbers after What's
New moved up by three in every build**, since the enum names them
always, which `GE_WATCHPAGE`'s Control tab numbers do not use),
`port/src/port_options.c`, `port_option_help.c`,
`port_settings_reset.c` and `port_settings_reset.h` (the three rows,
their help and their reset section, under the switch),
`port/src/joy_port.c` (thirteen lines under the switch: the three
settings are read, set and loaded from `midas.ini` through
`portRaOptionGet` and `portRaOptionSet` in `port_ra_game.c`),
`tools/midas_ini_help.txt`, `scripts/port/settings_reset.py`,
`scripts/port/lp64_equiv_profile.py`, `port/fast3d/png_decode.cpp` and
`png_decode.h` (`rgba_any`, compiled always and called only by the
badges; `rgba` decodes what it did), `port/src/port_ra_client.c` (the
`ra` command's body moved out to `port_ra_console.c`; `port_console.c`
calls it as before), `scripts/port/lp64_overlays_reviewed.txt` (the keyboard's wide buttons'
text, a line whose site changed) and `CMakeLists.txt` (the new files,
the switch for `front.c` and `port_options.c`, and the badge's PNG
bridge as an object library beside the renderer).

**Sources:** [the plan](../scripts/port/retro_achievements_plan.md);
`port/src/port_ra_client.c`, `port_ra_core.c`, `port_ra_login.c`,
`port_ra_memory.c`, `port_ra_memmap_us.c`, `port_ra_report.c`,
`port_ra_study.c`, `port_ra_fairplay.c`, `port_ra_toast.c`,
`port_ra_levels.c`, `port_ra_play.c`, `port_ra_game.c`,
`port_ra_rcheevos_prefix.h`, `port_http_async.cpp`, and for the menus
`port_ra_pages.c`, `port_ra_menu.c`, `port_ra_console.c`,
`port_ra_badges.c`, `port_ra_badge_rules.c`, `port_ra_badge_png.cpp`,
`port_ra_badge_draw.c`;
`port/include/port_ra.h`, `port_ra_core.h`, `port_ra_memory.h`,
`port_ra_report.h`, `port_ra_fairplay.h`, `port_ra_toast.h`,
`port_ra_levels.h`, `port_ra_play.h`, `port_ra_game.h`,
`port_http_async.h`, `port_ra_pages.h`, `port_ra_menu.h`,
`port_ra_client.h`, `port_ra_badges.h`;
`port/third_party/rcheevos`;
`scripts/port/test_ra_client.{sh,c,h}`, `test_ra_client_play.c`,
`test_ra_play.{sh,c}`, `test_ra_memory.{sh,c}`, `test_ra_menu.{sh,c}`,
`test_ra_client_menu.c`,
`test_remote_layout.c` (the Standard layouts' binding),
`ra_stub_server.py`, `ra_coverage.py`; `AGENTS.md` (the line under Repo-Local Guidance that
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
**Validation (RA-002, 2026-12-20):**

- `bash scripts/port/test_ra_memory.sh` passes at 32 and 64 bits in the
  goldeneye image and runs in the Windows release workflow's tests step:
  the view over a made-up map, with `-Wall -Wextra -Werror`. It holds the
  console's byte order behind RetroAchievements' addresses (a word as it
  is, a half at the other half's address, a byte with its low two bits
  turned over), bytes, floats, a column, a region answered by bytes, live
  values, pointers read as their record's N64 address at either pointer
  size (null, a 24-bit read, a pointer inside a record or outside the
  region, fewer records than before), a record answered by its members
  where the host put them, a worked-out word, that a read is never
  answered in part, and seven malformed maps refused.
- `test_ra_client.sh` now gives the client a one-word map and an
  achievement that reads it: supported, listed with its real size, and not
  among the unanswered reads, beside the two that still are.
- The owner's login in the installed game, then
  `python scripts/port/ra_coverage.py --exe build_win/IronSights.exe` on a
  32-bit Windows study build: once before the map (141
  achievements, all unsupported, 100 addresses unanswered) and twice with
  it (18 unsupported, 37 unanswered: the 27 the map leaves out and 10 guard
  slots the title screen does not have). Each run logged in by the stored
  token as `IronSights/1132-gc9cbf4692 (Windows) rcheevos/12.5`, loaded
  game 10073 by the ROM's hash and left no folder behind.
- A hidden Dam run of that build with `GE_RA_STUDY_PEEK` over 25
  addresses and no login: the menu, mission and difficulty words changed
  as the level loaded; `g_CurrentPlayer` and `g_ChrSlots` read as their
  stand-in addresses; the player's health read `0x3F800000`; the player's
  prop read `0x8006D240`, slot 266 of `g_Props` exactly; guards 0 and 1
  read their own numbers; the tile's word read an id and a room; address
  8 read `0x03400008`, the vector's jump; and a heap address was not
  answered.
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`
  on a build with all three switches passes both its runs with a third
  made-up achievement, which reads the low byte of the game's chosen
  difficulty through the map: the game unlocked it and told the stand-in
  server, beside the one that needs no memory, while the one that reads a
  heap address stayed unsupported. Its first form never unlocked: rcheevos
  holds back a condition that is already true as a set loads until it has
  been false once, so the achievement counts five frames instead.
- The report writer and the table of unanswered reads moved from
  `port_ra_client.c` to `port_ra_report.c`, and the peek to the study
  file, when the client passed the standards check's length for a file;
  the harnesses, the report run and the stand-in server run above were
  repeated after the move.
- The Windows game builds with the switch, the study switch and the test
  switch on with no warning.
- The 64-bit gate in the goldeneye image: CI's three trees compiled 403,
  454 and 452 files with none failed, `narrowing --check` (0),
  `unprototyped --check` (3, all allowed) and `lp64_pointer_types.py
  check` (121, as pinned) pass; two more trees with the switch and the
  study switch on, Linux and MinGW x64, compiled 487 and 485 files with
  none failed and no narrowing, the map among them, whose assertions on
  the console's sizes hold at 64 bits. `lp64_casts.py check` (24) and
  `lp64_overlays.py check --no-defects` (1,663 sites) pass on the host.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `test_harness_widths.sh`, `settings_placement.py`, `perf_markers.py`,
  `test_worktree_build.py`, the inventory and What's New checks.
- No benchmark, gallery or late-load audit: nothing drawn changed, the
  map reads memory and loads nothing, and no shipped build compiles it.
  What `rc_client_do_frame` costs a frame with the real set's reads is
  RA-003's to measure, when a player's build first runs it every frame.
- **Not done, not verified:** no achievement has been earned in play, so
  nothing yet shows a supported achievement unlocking when it should and
  only then; that is RA-003's play-test. Whether each variable holds what
  the console's does under the fork's own features (aiming down sights
  moves the gun, extra props change `g_Props`' slots) is unproved. The map
  was run on the 32-bit Windows build only; a 64-bit build compiles it in
  the gate and nothing more. A Linux game was not linked or run with the
  switch on, and neither was a Windows x64 one. The password line was not
  typed by hand by a session, only by the owner. Not read: RetroAchievements' forum
  announcement and the set's page (a bot check refused both), so the set's
  size in the plan (141 achievements) rests on a search snippet.

**Validation (RA-002, the heap study, 2026-12-21):**

- **How the layout was found.** The sources give the order and most of
  the sizes (`src/boss.c`, `src/memp.c`, `src/game/lvl.c` and the loaders
  they call). The sizes that come from a level's files were read from
  hidden runs of 20 levels of a 32-bit build with a temporary log of every
  level-memory allocation (removed again; nothing of it is committed),
  and the background header's from `load_bg_file`.
- **How it was checked.** The start of the level memory is what the ROM's
  first instructions clear to. In Control seven of the set's addresses,
  `0xD8` or `0xE8` apart, fall at offset 8 of seven drone gun records with
  no figure left to choose: the sum of the sizes above, which the
  background header's formula completes to the byte. Silo's, Streets' and
  Bunker 2's one address each falls on the start of a member of a door or
  vehicle record by the same sum. Each of the 15 player addresses, less
  one level's `-ma`, falls on a member of the player's record. That is
  agreement of independent figures, not a console's memory dump: no
  emulator was run.
- **Live values**, hidden runs of a 32-bit Windows study build with
  `GE_RA_STUDY_PEEK` and no login, twelve levels at once, with
  `PORT_RA_ABSENT_ZERO` set locally so that every address could be read in
  every level: each level answered its own addresses and 0 for the
  others', and none was refused. Statue's magazine read 7 (the PP7's),
  Depot's weapon number 4, Caverns' magazine `0x20` and its current item
  2, Cradle's and Caverns' crouch position 2, Surface 2's position word
  `0xC625CB24` (a float), Control's drone guns `0x00000004` (flags, top
  byte 0 until one is destroyed), Streets' vehicle `0x00000101`, and both
  doors 0 while shut. `g_CurrentPlayer` still read its stand-in address.
- `test_ra_memory.sh` passes at 32 and 64 bits with the new cases: a
  record with three places (answered at the place in use, absent at the
  others, a byte past the record), two places that overlap (a member's
  address at one answered as the member that lies there at the other, and
  refused where the map has none), a record of one level, an array past
  its count, absent as a failed read and as 0, and seven more malformed
  maps refused. `test_ra_client.sh` passes at both widths.
- `ra_coverage.py` on the build as committed: 141 achievements, 18
  unsupported, as before. On the local build with the 0 answer: 141
  achievements, 4 unsupported.
- The Windows game builds with the switch and the study switch on with no
  warning.
- **A fault from the commit before this one, fixed here.** The first
  RA-002 commit failed CI's harness job: `lp64_overlays.py check` lists
  the files Git tracks, the new `port_ra_memory.c` and
  `port_ra_memmap_us.c` were not yet tracked when it was run, and so its
  "1,663 sites, all reviewed" above did not include their four sites.
  Those and this change's one now have their lines in
  `scripts/port/lp64_overlays_reviewed.txt` and the pinned counts in
  `test_lp64_overlays.py` are 1,034 record and 298 stored;
  `lp64_overlays.py check --no-defects` (1,668 sites),
  `test_lp64_overlays.py` (88 tests) and `test_lp64_overlays_check.py`
  (29) pass on the host with the files tracked.
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`
  on a build with all three switches passes both its runs as before.
- The 64-bit gate in the goldeneye image: CI's three trees compiled 403,
  454 and 452 files with none failed, `narrowing --check` (0),
  `unprototyped --check` (3, all allowed) and `lp64_pointer_types.py
  check` (121, as pinned) pass; the two trees with the switch and the
  study switch on, Linux and MinGW x64, compiled 487 and 485 files with
  none failed and no narrowing.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `test_harness_widths.sh`, `lp64_casts.py check` (24), the inventory and
  What's New checks.
- No benchmark, gallery or late-load audit, for the reasons above: no
  shipped build compiles any of it.
- **Not done, not verified:** as above, and further: nothing compares
  these addresses with a console or an emulator running the game, so a
  wrong sum would show only as an achievement that never unlocks, or
  unlocks wrongly, in RA-003's play-test. The four levels' object records
  were read in their starting state only (no drone gun was destroyed and
  no door opened in a run). The 64-bit builds compile the new rows and
  nothing more.

**Validation (RA-002, the 0 answer, 2026-12-21):** the owner allowed a
level's record to read 0 in other levels, and `RA_OTHER_LEVEL` became
`PORT_RA_ABSENT_ZERO`.

- `ra_coverage.py` on a 32-bit Windows build of this change (as
  `IronSights/1134-gba50ec85d (Windows) rcheevos/12.5`): **141
  achievements, 4 unsupported**, with 12 addresses unanswered: the stack
  byte, the alarm pointer's byte and 10 guard slots the title screen does
  not have.
- `ra_stub_server.py` on a build with all three switches passes both its
  runs; the Windows game builds with them with no warning.
- `test_ra_memory.sh` and `test_ra_client.sh` pass at 32 and 64 bits (the
  view and its harness are unchanged from the study's commit).
- The 64-bit gate in the goldeneye image, as before: 403, 454 and 452
  files with none failed, `narrowing --check` (0), `unprototyped --check`
  (3, all allowed), `lp64_pointer_types.py check` (121); the two trees
  with the switches on, 487 and 485 files with none failed and no
  narrowing. `lp64_casts.py check` (24), `lp64_overlays.py check
  --no-defects` (1,668 sites), `bun scripts/bright-builds-check.ts all`
  (0 findings), the inventory and What's New checks pass.
- **A fault from the study's commit, fixed here.** CI's macOS test job
  failed on it: `test_ra_memory.c` gave four of its regions their members
  by position, which stopped short of the members that commit added;
  GCC accepts that under `-Wextra` for an array filled by index and
  clang does not. They name their members now, as the map's and the
  client harness's regions already did. No clang is on this machine, so
  the fix is checked by CI's run of this commit.
- The live values of the study's validation above were read from a build
  with this answer, so they stand for the committed build.
- **Not done, not verified:** as above. No run played a level through to
  see one of these 14 unlock or stay locked.

**Validation (RA-002, the alarm sound's pointer, 2026-12-21):**

- The two notes were read in the owner's Chrome, with the owner's say,
  on RetroAchievements' code notes page for the game; only their meaning
  is recorded here, in this entry's words. The achievements' own pages
  show no logic to the owner's account, and none was read.
- `test_ra_memory.sh` passes at 32 and 64 bits with a word worked out
  from fixed storage (0 while its host pointer is null, a stand-in
  address while it is set, read whole, as a half and as the one byte the
  set reads) and a worked-out word with no function refused.
  `test_ra_client.sh` passes at both widths.
- A hidden Surface run of a 32-bit Windows study build with
  `GE_RA_STUDY_PEEK` and a temporary hook (not committed) that set the
  alarm off after 40 seconds and switched it off after 60: the byte read
  0, then `0x2F` and the word `0x802F0000` from the next second until the
  alarm was switched off, then 0 again.
- `ra_coverage.py` on the build of this change (as
  `IronSights/1135-ged1ff9ef3 (Windows) rcheevos/12.5`): **141
  achievements, 3 unsupported**, with 11 addresses unanswered: the stack
  byte and 10 guard slots the title screen does not have.
- **A fault in `ra_stub_server.py`, fixed here.** Its check read only the
  first award the server received and required it to be the achievement
  that reads no memory. Since the map's achievement was added the game
  sends two awards, whose requests arrive in either order, so the run
  failed whenever the other came first; it had passed each time until
  now. It reads every award: both in casual mode, and exactly the two the
  build can answer. Three runs in a row pass.
- The Windows game builds with all three switches with no warning.
- The 64-bit gate in the goldeneye image, as before: 403, 454 and 452
  files with none failed, `narrowing --check` (0), `unprototyped --check`
  (3, all allowed), `lp64_pointer_types.py check` (121); the two trees
  with the switches on, 487 and 485 files with none failed and no
  narrowing. `lp64_casts.py check` (24), `lp64_overlays.py check
  --no-defects` (1,668 sites), `test_lp64_overlays.py`,
  `test_harness_widths.sh`, `bun scripts/bright-builds-check.ts all` (0
  findings), the inventory and What's New checks pass.
- CI on the commit before this one (`ed1ff9ef`) passed every job, the
  macOS one included, which settles that commit's clang fix.
- **Not done, not verified:** as above. The alarm's on value rests on
  the set's note and on where the console's permanent memory ends, not
  on a console's memory; a condition that wants another byte of that
  pointer would see the stand-in's.

**Validation (RA-003, 2026-12-21):**

- `bash scripts/port/test_ra_play.sh`, new, passes at 32 and 64 bits in
  the goldeneye image and is in the Windows release workflow's tests
  step. It compiles the two pure files with `-Wall -Wextra -Werror` and
  holds: every fair-play reason, their order, Explosive Rounds' two
  values, each name and notice, the switch list's first and last; text
  made printable ASCII; the queue on a made-up clock that wraps during
  the case (one at a time, each kind's time, the fades, a pop-up
  beginning once, which kinds ring, no duplicate, what a full queue
  gives up); the progress line and the challenges.
- `bash scripts/port/test_ra_client.sh` passes at 32 and 64 bits with
  three more cases beside rcheevos and the stand-in server
  (`test_ra_client_play.c`). **Play:** the login summary; the server's
  notice shown as one, with no unlock, sound or request; `ra status`
  (active, the presence line the made-up script gives, the cost line); a
  challenge shown and hidden; a pause by Enemy X-Ray during which 30
  frames with every condition true earn nothing and send nothing, the
  reason changing to Allow Noclip, the notice said again at a mission's
  start and not in the menus; the pause's end, after which what was
  already true earns nothing until it has been false; an unlock with one
  award in casual mode (`h=0`), its pop-up's two lines, and the bell
  ringing when the pop-up comes up and not before; a Suspend Point
  saved at a count of 4 of 10 and loaded at 7, which goes on from 4; a
  point with no side file and a damaged side file, each resetting the
  count; completion with its pop-up and bell; logout clearing the
  pop-ups, and a save after it removing the side file. **A debug
  switch** (`GE_INVIS`): no `startsession`, the notice naming the
  switch, nothing earned or sent with every condition met. **The study
  run:** no `startsession`, `met, not sent`, no award, no bell, and its
  cost line.
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`
  on a 32-bit Windows build with all three switches passes its four
  runs, hidden and silent, as `IronSights/1135-ged1ff9ef3 (Windows)
  rcheevos/12.5`: the password and token runs as before, with each
  unlock's pop-up queued, and the token run going on to the first ping, which
  carries the made-up script's rich presence line; a run with Enemy
  X-Ray on in its `midas.ini` (3 requests, `achievements paused: Enemy
  X-Ray`, no award); and a run with `GE_INVIS=1` (`login2` and
  `achievementsets` only, rcheevos' `spectating`, `achievements paused:
  GE_INVIS`). `--env NAME=VALUE` is new, and a run's pictures and sound
  capture are kept in a folder of its name under `--keep`. Pictures from
  one such run (1920x1081, deleted since) showed the login summary and
  an unlock's pop-up top right inside the 4:3 band; the text sizes were
  raised a little afterwards and not pictured again.
- The sound capture above was of that script's runs.
- This change was then put on top of the alarm pointer's commit, and
  the three harnesses, the Windows build (no warning), the stand-in
  run's four runs and the cast and overlay checks passed again on the
  two together. The gate's trees were not compiled again: the two
  changes share no source file.
- The real set's cost: `python scripts/port/ra_coverage.py` with the
  owner's stored login, hidden, in spectator mode, three runs (title
  screen; `--stage 33 --frames 3600`; `--stage 23 --frames 3600`), the
  figures above. A fourth on the final build (`--stage 33 --frames
  1800`: 947 frames, mean 85.1, most 293) reported 141 achievements, 4
  unsupported (that build was from before the alarm pointer's row
  above, which makes it 3), `rich presence: the set has a script`, and
  `server warning: Warning: Unknown Emulator` where the earlier runs
  had logged it as met and not sent.
- The Windows game builds with the three switches with no warning. A
  build without the switch compiles none of the new files; the hooks
  are under `GE_RETROACHIEVEMENTS`.
- The 64-bit gate in the goldeneye image (6 min 44 s for five trees):
  CI's three trees compiled 403, 454 and 452 files with none failed,
  `narrowing --check` (0), `unprototyped --check` (3, all allowed) and
  `lp64_pointer_types.py check` (121, as pinned); the two trees with the
  switch and the study switch on, Linux and MinGW x64, compiled 491 and
  489 files with none failed, no narrowing and no unprototyped call in
  the new files. `lp64_casts.py check` (24) and `lp64_overlays.py check
  --no-defects` (1,668 sites: the new files add none) with
  `test_lp64_overlays.py` (88 tests) pass on the host with the new
  files tracked.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `test_harness_widths.sh`, the settings placement and reset checks
  (no setting is added), the PERF marker, inventory and What's New
  checks.
- No benchmark (the reasons are with the triangle figures above), no
  gallery, and no late-load audit: the audit's runs are harness runs,
  which never have a client, so it cannot show a pop-up or ring the
  bell. Both use what is already loaded: the game's own text path and
  fonts, and a sound from the bank the lifts use. The one new file work
  is a Suspend Point's side file, read and written as the point is.
- **Not done, not verified:**
  - **No achievement has been earned in play.** Nothing here has been
    played against RetroAchievements beyond the hidden spectator runs
    above, which send no unlock: the owner's play-test of a few
    achievements is what RA-003 still waits on, and it is where a wrong
    row of the map, a pop-up that reads badly on a real screen or a
    bell that is too quiet or too loud would show.
  - Suspend Points with a set loaded are held by the harness only; no
    point was saved or loaded in the game with a client running (the
    Suspend Point audit is a harness run).
  - The pop-ups were pictured once, at one window size, on the title
    screen: not in a mission, in split screen, at 4:3 or with the Steam
    Deck's or a small window's view, and the progress line and the
    challenges have not been pictured at all.
  - The bell was measured, not heard, and only over the boot music.
  - The 64-bit builds compile the new files and nothing more; no Linux
    game was linked or run with the switch on.
  - Rich presence was seen working with the made-up script only. The
    real set has a script; what it reads, and so whether the line it
    gives is right, is not known: the study report lists achievements'
    references, not the script's, and no run looked at the line.

**Validation (RA-002, the main thread's stack byte, 2026-12-21):** the
owner asked for research into the last 3 achievements and then allowed
the answer.

- The research read the ROM's code with scratch scripts (not committed):
  each function's first instructions for the size of its frame, and a
  walk of direct calls from `mainproc` (`0x7000089C`) for the routes to
  `texLoad`. The route from the draw path is `mainproc`, `bossEntry`,
  `bossMainloop` and six frames under it to `texLoad` at `0x438`,
  `texInflateNonZlib` at `0x1430` and `texInflateHuffman` at `0x44D8`,
  whose frame puts the byte `0x24CA` above its stack pointer, in the
  frequency table that starts at `0x2078`.
- Two hidden runs of a 32-bit Windows study build with
  `GE_RA_STUDY_PEEK`: on the title screen the byte read 0 each second; in
  a run that jumps to Dam it read 0 while the title was up and 1 from the
  first second in the level on. The bytes on either side were not
  answered in both.
- `ra_coverage.py` on a build of this change, with RA-003's commit under
  it (as `IronSights/1140-g27996a411 (Windows) rcheevos/12.5`): **141
  achievements, 0 unsupported**, with 10 addresses unanswered, the guard
  slots the title screen does not have. A build from before RA-003's
  commit gave the same.
- `test_ra_memory.sh`, `test_ra_client.sh` and `test_ra_play.sh` pass at
  32 and 64 bits and `ra_stub_server.py` passes. The Windows game builds
  with all three switches with no warning.
- The 64-bit gate in the goldeneye image, before RA-003's commit was
  under this one: 403, 454 and 452 files with none failed, `narrowing
  --check` (0), `unprototyped --check` (3, all allowed),
  `lp64_pointer_types.py check` (121). The two trees with the switches
  on, which alone compile the map, with RA-003's commit under this one:
  491 and 489 files with none failed and no narrowing.
  `lp64_casts.py check` (24), `lp64_overlays.py check --no-defects`
  (1,668 sites), `test_lp64_overlays.py`, `test_harness_widths.sh`, `bun
  scripts/bright-builds-check.ts all` (0 findings), the inventory and
  What's New checks pass.
- **Not done, not verified:** the byte staying 1 after a return to the
  menus rests on reading the code, since no hidden run leaves a level.
  No console or emulator was watched, so what the byte holds there at
  each moment is worked out, not seen. No achievement has been earned in
  play; the three that read this byte are for RA-003's play-test.

**Validation (RA-003, the pop-ups' place, 2026-12-21):** after the
owner's first play-test (Dam; a pop-up was seen, and a challenge's box
stayed up for the mission).

- `test_ra_play.sh` holds `portRaToastTop` (the row under the notice
  with nothing above, and 3 under an edge that reaches lower) and passes
  at 32 and 64 bits with `test_ra_client.sh`; `test_hud.sh` passes.
- The Windows game builds with the switch with no warning and was
  installed for the owner's play-test.
- **Not pictured:** no hidden run can put an objective card or a
  subtitle bar under a pop-up (a harness run has no client, and a run
  with `GE_STAGE` is paused and starts in the mission's opening shot,
  where the HUD is off), so this rests on the rule's harness and on the
  owner's look at it in play.

**Validation (RA-003, reading the pop-ups, 2026-12-21):** after the
owner's second look (the challenge's box explained nothing, and the
pop-up at Dam's end went before it could be read).

- `test_ra_play.sh` holds the new kind (its heading, 7 s, no bell), an
  unlock's 7 s through the queue's times, and the drawn clock (a frame's
  step, a stall counted as a quarter second, a host clock that goes
  back), and passes at 32 and 64 bits. `test_ra_client.sh` passes at
  both with the play case holding that a challenge is explained as it
  begins, not again when it ends and begins in the same mission, and
  again in the next, with the achievement's title and description and
  no bell.
- `ra_stub_server.py` passes its four runs on a 32-bit Windows build
  with all three switches, its first achievement now having a
  description of 70 characters. A picture from the token run (1920x1081,
  deleted since) shows the unlock's pop-up with that description on two
  lines, split between words, inside a taller panel.
- The Windows game builds with the switch with no warning and was
  installed for the owner's play-test.
- **Not done, not verified:** the challenge's pop-up and a pop-up over a
  mission's end were not pictured or seen in play; whether 7 s is
  enough, and whether the explanation reads well with the real set's
  descriptions, is for the owner's look. The 64-bit gate was not run
  again for these two changes until the commit that carries them.

**Validation (RA-003, the unlock's sound, 2026-12-21):** the owner did
not like the bell and asked for a key's pickup chime.

- `test_ra_client.sh` passes at 32 and 64 bits with the play case
  holding `ra sound`: no number asks for the unlock's sound, a number
  for that sound, and a number past the last, a negative one or one
  with letters after it prints the usage line and plays nothing.
  `test_ra_play.sh` passes at both.
- Three hidden runs of the Windows game with the switch (no login, no
  client; `GE_CONCMD` with `ra sound`, `ra sound 229` and `ra sound 7`),
  each captured and compared with a run that plays nothing: `ra sound`
  and `ra sound 229` differ from it in the same two fifths of a second
  by the same amount, so the unlock's sound is the chime, and `ra sound
  7` is the bell, about 1.2 s.
- The Windows game builds with the switch with no warning and was
  installed for the owner's play-test.
- **Not verified:** the chime was measured, not heard, and not yet
  heard by the owner as an unlock's sound; stopping a looping sound with
  a second `ra sound` was not tried on one.

**Validation (RA-003, the owner's second play-test, 2026-12-21):** the
owner liked the chime, could not read a challenge's text, saw a Depot
challenge start on Dam, found the challenge's box in the way of play and
all the pop-ups' text too small, and asked about a Bond music cue.

- **The Depot challenge on Dam is the set's, as far as a study run can
  tell.** Hidden report runs into Dam with the opening shot skipped
  (`GE_SKIPINTRO=1`, 3,600 frames, about 1,845 of the set's): `ge: ra:
  challenge began: From Russia With Love` at 00 Agent and at Agent
  alike, and at 00 Agent with other-level records read as 0, 1 and 255
  (`GE_RA_STUDY_ABSENT`). So it rests neither on the difficulty nor on
  the zeros: what the achievement asks of the level, the difficulty and
  the weapon must be in the conditions that earn it, which rcheevos
  does not count towards a challenge being under way. It did not begin
  in the 650 frames of a run left in the opening shot. Not shown:
  whether another client starts it on Dam too, which only that client
  can say; a wrong row elsewhere in the map is not ruled out.
- `test_ra_play.sh` holds the new kind, the reading time (60 ms a
  character past 60, to twice the kind's time), a description kept to
  255 characters, a long pop-up staying its longer time, the wrap (whole
  words to a line, the last line taking the rest, a word too wide, text
  that cannot be measured) and the challenge lookup, and passes at 32
  and 64 bits. `test_ra_client.sh` passes at both with the play case
  holding: no explanation outside a mission; one as a mission starts;
  the loss said once a mission and not for an earned challenge; no
  second explanation in the next mission; `ra status` naming what is
  under way; `ra music` with a short track, a long one, one with no
  data and bad arguments. `test_ra_memory.sh` passes at both.
- `ra_stub_server.py` passes its four runs on a 32-bit Windows build
  with all three switches; its set gained a challenge that is always
  under way and a description of 152 characters. Pictures of the token
  run every 250 frames (1920x1081, deleted since) show the login
  pop-up, the long unlock on four lines in a box 210 units wide, a
  short unlock, and one orange mark above them and alone afterwards.
- `ra music` in two hidden captured runs of that build, the command
  given 300 frames in (`GE_CONCMD_FRAME`), each compared with a run
  that plays nothing: track 54 differed from 5.0 s to 7.8 s and not
  after, so it played over the title's music and left it as it was;
  track 44 from 5.2 s to the capture's end at 9.0 s. Longer captures
  (20 s) did not line up with the silent run from before the command
  on, so the other tracks' lengths were not measured.
- The standards check has no finding and the cast and overlay checks
  pass. The Windows game builds with the switch with no warning and was
  installed for the owner's play-test.
- **Not done, not verified:** the challenge's two pop-ups and a pop-up
  under an objective card were not pictured or seen in play (a hidden
  mission run is paused, and the report runs were not pictured);
  `ra music` was not tried in a mission, nor a long track taking the
  main player; no music cue is used for an unlock; the 64-bit gate was
  not run for these changes until the commit that carries them.

**Validation (RA-003, the owner's third play-test, 2026-12-21):** the
owner kept the chime, found no music track right for an unlock, still
did not want Depot's challenge shown on Dam, and asked for a control
that opens the marks, named on screen for keyboard and controller, with
L1 as its likely default.

- `test_ra_play.sh` passes at 32 and 64 bits with two new cases: the
  missions a description names (a whole word with its capital, the
  shared names with and without a number, none) and where each is
  shown; and the challenges by mission, the cards opening on a press,
  closing on a second, after 10 s and after 20 s for long text, a press
  with nothing to show, and challenges of other missions not using up
  the four marks.
- `test_ra_client.sh` passes at both with a new case, `missions`, on a
  made-up set of two challenges, one naming Depot: only the other has
  a mark in the menus and in Dam; Depot's is neither explained nor said
  lost there; `ra status` lists it as for another mission; a press
  opens the card with the description and a second closes it; a press
  in the menus is not kept; in Depot its challenge is explained, marked,
  opened and said lost.
- `test_remote_layout.sh` passes at both with the three Standard
  layouts binding the left shoulder to the action and no other layout
  binding it.
- `ra_stub_server.py` passes its four runs on a 32-bit Windows build
  with the switch and `GE_RA_TEST`; its set gained a challenge whose
  description names Depot, which the runs must log as not shown.
- **The real set**, hidden report runs of a study build with
  `GE_SKIPINTRO=1` at 00 Agent, pictured every 120 frames
  (`ra_coverage.py --shots`, new; the pictures show the set's text and
  were deleted). In Depot: `challenge began: From Russia With Love`,
  its CHALLENGE STARTED pop-up on three lines, the mark with "H"
  beside it, and after a press of the action (`GE_JOYPORT_AUTO`) the
  card headed "CHALLENGE (H to close)". In Dam: `challenge began: From
  Russia With Love (not shown: its description names another
  mission)`, and no mark, pop-up or card in any picture, the press
  included.
- A hidden start of the Windows game with the switch logs no complaint
  from the input tables' order check. It builds with no warning and was
  installed for the owner's play-test.
- **Not done, not verified:** no controller was used, so the left
  shoulder's press, the button's name beside the marks and the Controls
  row were not seen; nothing was built without the switch after the
  change to `input_pc.c`'s layout reader until the 64-bit gate, which
  was held, with the commit, until the owner has tried these; several
  cards at once were not pictured.

**Validation (RA-003, the owner's fourth play-test, 2026-12-21):** the
owner found the marks and the control better, saw Depot's 00 Agent
challenge in Depot on Agent, found the control's letter small and out of
line with the mark, and asked for the marks to dim when left alone, as
the health and armour gauges do.

- `test_ra_play.sh` passes at 32 and 64 bits with two more cases: the
  difficulty a description names and where each is shown; and the
  marks' opacity, whole for 3 s, dimmed by 4 s, woken by a mark coming
  or going, by a mission's start and by the cards, and not by a
  challenge that has no mark here.
- `test_ra_client.sh` passes at both; its `missions` case's Depot
  challenge now names 00 Agent and is neither shown nor explained in
  Depot on Agent, then explained in Depot on 00 Agent.
- **The real set**, hidden report runs of a study build in Depot with
  `GE_SKIPINTRO=1`, pictured (deleted since). On Agent (`GE_DIFF=0`):
  `challenge began: From Russia With Love (not shown: its description
  names another mission or difficulty)` and no mark. On 00 Agent
  (`GE_DIFF=2`), a picture every 60 frames: the mark with "H" beside
  it, the letter's middle on the square's, whole in the first seven
  pictures after it came and at a quarter of that from the tenth on.
- The Windows game builds with the switch with no warning and was
  installed for the owner's play-test.
- **The mark's spacing** (the owner, later that day: the letter had
  less room on the mark's side than on its others). Measured in a
  hidden stand-in run's picture at 1920x1081, keyboard, the default
  Text Style: the "H" had 13 pixels of panel to its left, 9 to the
  mark, 11 above and 13 under; with the gap a unit wider it has 13,
  12, 11 and 13. The mark keeps 11 to its right and 7 above and under.
  Another Text Style or a controller's button name was not measured.
- **Not done, not verified:** as the third play-test's list; and Secret
  Agent and 007 mode were not run, nor a description that names Agent.
  Whether the set earns an easier difficulty's achievement at a harder
  one was not known then: the study report leaves out what the set
  compares, by its own rule, so only play could say.
- **The owner's play** settled it the same day: Runway finished on
  Secret Agent earned Secret Agent's achievement only. The rule became
  the named difficulty alone; `test_ra_play.sh` and `test_ra_client.sh`
  pass at 32 and 64 bits with their cases changed to it.
- **Before the push** (the play-tests' changes together): the 64-bit
  gate passes on CI's three trees (0 failed; narrowings, unprototyped
  calls and pointer-only types as pinned) and on two trees with
  `GE_RETROACHIEVEMENTS` and `GE_RA_STUDY` on. The second pair found
  one unprototyped call, `strncmp` in the new `port_ra_levels.c` (the
  game's `include/string.h` declares none); the file has its own
  `startsWith` now. `test_ra_play.sh`, `test_ra_client.sh`,
  `test_ra_memory.sh`, `test_states.sh`, `test_remote_layout.sh`,
  `test_hud.sh`, `test_ads.sh` and `test_harness_widths.sh` pass at
  32 and 64 bits; the cast, overlay, standards, settings, inventory
  and What's New checks pass.

**RA-003 done (2026-12-21):** on the owner's word, after the four
play-tests above. In a build with the switch on the owner earned
achievements on Dam and on Runway, the latter on Secret Agent, and
none unlocked wrongly. Left unverified, for RA-004 or the next play:
Suspend Points with a set loaded, held by the harness only; the
Achievement Challenges control on a controller (the left shoulder's
press, the button's name beside the marks, the Controls row); several
challenge cards open at once; and the real set's rich presence line.

**Validation (RA-004, 2026-12-22):**

- `bash scripts/port/test_ra_menu.sh` (new, ROM-free, 32 and 64 bits,
  named in `windows-release.yml`): the list's lines (headings, titles
  with points, wrapped descriptions, an earned entry's one line, an
  entry never split over two screens, a list cut at its capacity); the
  account's lines for each state at the folder's width and the watch's,
  the longest username, count and reason included; every printable
  character reached by a key and the four keys' names; the masked field;
  what each setting shows, rings and holds; a badge's name and address
  rules and its sampling; and the PNG bridge on pictures the test builds
  itself (RGBA, a palette with transparency, a 1-bit palette, grey, grey
  with alpha; refused: cut short, empty, not a PNG, 16-bit, interlaced,
  too few rows, 1,025 wide and a header claiming a billion wide).
- `bash scripts/port/test_ra_client.sh`, 32 and 64 bits, gained a menu
  case (`test_ra_client_menu.c`) against the fake server in the same
  process: a refused username, a failed login in the server's words, one
  request at a time, a login that stores the token and never the
  password, the pause's reason on the page; the list's lines, kinds and
  serial through a login and an unlock (laid out once, not at every
  look); the watch's list by mission and its Next and Previous; log out.
  Badges: none asked for or stored while a mission is played, each
  asked for once and a missing one twice, every request over https with
  the client's User-Agent, two achievements sharing one picture fetched
  once, one that is not a picture not kept, and which badges a mission's
  load makes ready, a waiting pop-up's included.
- `test_ra_play.sh`, `test_ra_memory.sh` and `test_harness_widths.sh`
  pass at 32 and 64 bits; `test_http_transport.sh` at 64 (the image has
  no 32-bit libcurl, as before); `test_enhanced_fonts.sh`,
  `test_hd_textures.sh` and `test_open_fonts.sh`, the decoder's other
  users, pass.
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`
  (a `GE_RA_TEST` build, hidden and silent): PASS over its four runs.
  The stand-in server now serves badges: a square with a clear corner,
  a 32 by 32 four-colour palette picture, a grey gradient, one that is
  text and one that is missing. The first run asks for each good one
  once, the bad one once and the missing one twice, logs `badge 00003
  could not be decoded` and `badges: 3 of 5 ready`; the later runs ask
  only for the two that failed, the three good ones being read from
  the folder.
- **Pictures, hidden, of the test build against the stand-in server**
  (each page put up by a harness switch, which pauses achievements, so
  the Account page reads "Paused for fair play: GE_MENU"): the
  Achievements page in the folder and on the watch; the Iron Sights
  page with its new row in both; Reset Settings with its Achievements
  line; the Account page logged in and logged out, in both; the
  keyboard over the Account page for the username, for the password
  (stars) and on the marks, with KEY: DOUBLE QUOTE in the title; the
  list's two screens with badges, and logged out; the watch's list.
  In a run that reached Dam by recorded Start presses, with no debug
  switch and so not paused: an unlock's pop-up with its badge at the
  title screen, the same pop-up still up in Dam's opening with its
  badge, CHALLENGE STARTED with its badge, and the challenge's card,
  opened by a recorded press of the Achievement Challenges control,
  with its badge.
- **What the pictures found, fixed before this commit:** a badge stored
  as one 64 by 64 image drew its lower half twice (two halves now); a
  pop-up carried from the menus into a mission lost its badge (a
  waiting pop-up's badge is made ready in the load now); the watch's
  Account page ran past its seven rows (the shorter wording); and the
  login keyboard in the small font showed no case and no legible `@`
  (the frontend font, and the four keys' names).
- **Late loads.** In the run that reached Dam unpaused, `GE_LATELOG`
  has two uploads of 64 by 32 (a badge's halves, 13 microseconds each)
  at the title screen, when the first pop-up drew its badge, and none
  in Dam: the three badges shown there were taken in its load. The same
  run logged out has the same warning line as logged in (a model of the
  menus, not this work). `python scripts/port/late_load_audit.py --stage
  dam --stage runway --no-pack`, hidden, of a build with the switch and
  one without from the same sources: `--compare` reports the same 1,545
  and 383 late events by kind and name, and no shader compiled in play.
  **The audit cannot show a badge**: its runs are harness runs, in which
  the client is never started, so it holds only that a build with the
  switch loads nothing more in play; the badges' own evidence is the
  unpaced run above and the harness's due list. An audit of the build
  from before this change was not run.
- **Not benchmarked** (a fixed number of triangles through an existing
  path, and nothing drawn while no badge is shown; the figures are
  under Badges above). No gallery: no hand, arm, wardrobe or weapon
  icon code changed.
- **The 64-bit gate** in the goldeneye image (GCC 13), about 25 minutes
  for five trees with the harnesses sharing the machine:
  `lp64_diagnostics.py gate` over CI's three trees compiled 403, 454
  and 452 files with none failed; `narrowing --check` (0),
  `unprototyped --check` (3 calls, all allowed) and
  `lp64_pointer_types.py check` (121, as pinned) pass. Two more trees
  with `GE_RETROACHIEVEMENTS` and `GE_RA_STUDY` on, Linux and MinGW x64,
  compiled 499 and 497 files with none failed and no narrowing, and
  their only unprototyped calls are the two allowed ones every video
  tree has. `lp64_casts.py check` (24, all allowed) passes on the host.
  `lp64_overlays.py check --no-defects` found two sites: a cast in
  `port_ra_badge_draw.c`, removed, and the keyboard's wide buttons'
  text, whose reviewed line changed with its site; it passes at 1,668
  sites, all reviewed, and `test_lp64_overlays.py` at its pinned counts.
- **Builds** (Windows, 32-bit, from this worktree): with the switch off
  (no warning), with the switch on (no warning; the build left for the
  owner's play-test) and with the test switch too (no warning). In a
  harness run the build with the switch on shows the Account page as
  "RetroAchievements is off in this run." with both buttons dim.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `settings_placement.py`, `settings_reset.py`, `perf_markers.py`,
  `test_lp64_equiv.py` (in the image), the inventory and What's New
  checks pass.
- **Not verified, for the owner's play-test:** the menus by hand, on a
  keyboard, a mouse and a controller (moving through the keyboard,
  CAPS and SYM, the second of plain text in the masked field, a typed
  password, BACK at each step, a refused username, the Yes/No of Log
  Out, the watch's two presses, the list's Next and Previous); a login
  to RetroAchievements itself from the page, since a session never
  types the owner's password; the real set's list and its real badges,
  since no request went to RetroAchievements from this work, so the
  forms its PNGs come in are not known; the Enhanced fonts on these
  pages; and a controller's press of the Achievement Challenges
  control, left from RA-003.

**Validation (RA-004, the list's groups and two-row badges, 2026-12-22):**

- `bash scripts/port/test_ra_menu.sh`, 32 and 64 bits, gained
  `scripts/port/test_ra_menu_groups.c` (a file of its own:
  `test_ra_menu.c` is near the length limit): the groups' numbers and
  names; which groups hold an achievement (the mission its description
  names, two missions for the name two share, General for none or for
  no description, the three state groups only while it is not earned);
  the index's counts and each row and page sentence; an entry of two
  rows at least (a title alone is followed by a blank row, an earned one
  keeps its description) that never starts on a screen's last row; and
  the entry's rows held between one and a screen.
- `bash scripts/port/test_ra_client.sh`, 32 and 64 bits: the menu case
  now reads the index (no rows logged out; after a login the totals
  line and four rows, Earned, Dam, Depot and General, with their
  counts), opens Dam (its count, those to earn before the earned, an
  earned one with its description, nothing of another mission), sees
  the serial change when a group is opened and at an unlock, the
  index's counts move at the unlock while the open page stays Dam's,
  the Earned page hold both earned, and a group number out of range
  show no page. Its badge and watch checks are as before.
- `test_ra_play.sh`, `test_ra_memory.sh` and `test_harness_widths.sh`
  pass at both widths. The two harnesses' sources, `port_ra_pages.c`,
  `port_ra_levels.c` and `port_ra_menu.c` pass a clang syntax check
  with `-Wall -Wextra -Werror` (emcc 6.0.13), for CI's macOS job.
- `python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe`
  (a `GE_RA_TEST` build, hidden and silent): PASS over its four runs.
- **Pictures, hidden, of the test build against the stand-in server**
  at 1280 by 720 (`GE_MENU=zl`, and `GE_MENU=zk` with `GE_RAGROUP`):
  the index logged in (the totals line in the lighter ink, then Dam,
  Depot, General and Cannot Be Earned Here with their counts) and
  logged out (the sentence, no rows); the pages of Dam, Depot, General
  and Cannot Be Earned Here, each under its name with its count, the
  badges two rows high beside title and description, a five-line
  description running on under its badge, an entry whose badge did not
  decode indented the same with no picture. **No picture has an earned
  entry**: a page put up by a harness switch pauses achievements and
  starts no session, so the stand-in server's unlocks never arrive; the
  earned entries' order and lines are held by the harness, and their
  dim title and bright badge are drawn by the code the single list
  used, which its pictures showed.
- **Not benchmarked and no late-load audit:** the badges are the same
  textures, made ready at the same times, drawn through the same path
  and no more of them on a screen (figures under Badges above); nothing
  is read, decoded or uploaded that was not before. No gallery: no
  hand, arm, wardrobe or weapon icon code changed.
- **The 64-bit gate** in the goldeneye image, over five trees: CI's
  three compiled 403, 454 and 452 files with none failed; `narrowing --check` (0),
  `unprototyped --check` (3, all allowed) and `lp64_pointer_types.py
  check` (121) pass; the two trees with `GE_RETROACHIEVEMENTS` and
  `GE_RA_STUDY` on compiled 499 and 497 with none failed and no
  narrowing. `lp64_casts.py check` (24, all allowed),
  `lp64_overlays.py check --no-defects` and `test_lp64_overlays.py`
  pass on the host.
- **Builds** (Windows, 32-bit, from this worktree): no warning with the
  switch off, on, or on with the test switch.
  `bun scripts/bright-builds-check.ts all` (0 findings),
  `settings_placement.py`, `settings_reset.py`, `perf_markers.py` and
  the inventory and What's New checks pass.
- **Not verified, for the owner's play-test:** the index and a group's
  page by hand on any input (a row's press, B back to the index, Next
  and Previous in a long group); the real set's division among the
  missions and how long General is; an earned entry's look; and the
  real badges at 36 units.

**Validation (RA-004, the share earned, 2026-12-22):**

- `test_ra_menu.sh` and `test_ra_client.sh`, 32 and 64 bits: the share
  for 12 of 141, 2 of 7, a third and two thirds, none, every one, one
  short of 2,000 (99.9, not 100.0), one of 5,000 (0.1, not 0.0), none of
  none and more than every one; the totals on one line and, when longer
  than the line, on two; the Account page's lines at both widths (the
  watch's longest, "141 of 141 earned (100.0%).", still one line of its
  six rows); and the index's and a group's lines through a login and an
  unlock.
- Pictures, hidden, of the test build against the stand-in server: the
  index, the General page and the folder's Account page each show the
  share, the `%` and the brackets drawn by the folder's font. The
  watch's Account page was not pictured this time (the run did not open
  the watch); its line is the harness's.
- The 64-bit gate over the two trees that compile these files (the
  switch and the study switch on, Linux and MinGW x64): 499 and 497
  files, none failed, no narrowing, and no unprototyped call but the two
  every video tree has. CI's three trees compile neither file and were
  not built again. `lp64_casts.py check`, `lp64_overlays.py check
  --no-defects`, the clang syntax check of the changed files and
  `bun scripts/bright-builds-check.ts all` pass; the Windows build has
  no warning with the switch on and with the test switch too.

**Validation (RA-004, View on RetroAchievements, 2026-12-22):**

- `test_ra_menu.sh`, 32 and 64 bits: the address for a game's number,
  the largest number included, none for number 0 and none for too
  little room. `test_ra_client.sh`, 32 and 64 bits, with a stand-in for
  the browser: logged out, a press asks no browser and the row says to
  log in; with the set loaded, one press asks for
  `https://retroachievements.org/game/4242` (the harness's made-up
  game), with no name and no token in it, and the row says it opened;
  a browser that does not come is said so; opening the page puts the
  first words back. `test_ra_play.sh` and `test_harness_widths.sh`
  pass; the changed files and `port_ra_site.c` pass the clang syntax
  check.
- A picture, hidden, of the test build's Achievements page in the
  folder: the row above Reset This Page, with its help line under the
  crosshair. **The watch's row was not pictured**: three hidden runs did
  not get the watch open. **No press was made in the game** by this
  work, since a press opens a browser on the owner's desktop.
- **Tried by the owner (2026-12-23)**, Windows, the installed build of
  commit `7cd04f61`: the row opened Chrome at the right page. The
  watch's row, Linux, macOS and a Steam Deck have not been tried.
- `ra_stub_server.py` against the test build: PASS over its four runs.
- The 64-bit gate over five trees: CI's three compiled 403, 454 and 452
  files, none failed, with `narrowing --check` (0), `unprototyped
  --check` (3, all allowed) and `lp64_pointer_types.py check` (121)
  passing; the two with the switch and the study switch on compiled 500
  and 498 (one more, the new file), none failed, no narrowing, and no
  unprototyped call but the two every video tree has. `lp64_casts.py
  check`, `lp64_overlays.py check --no-defects`, `test_lp64_overlays.py`,
  `settings_placement.py`, `settings_reset.py`, `perf_markers.py` and
  `bun scripts/bright-builds-check.ts all` pass. The Windows build has
  no warning with the switch off, on, or on with the test switch.
- Not benchmarked and no late-load audit: a row of text, and nothing
  loaded or drawn that was not before.

**RA-004 marked done (2026-12-23):** on the owner's word, after the
play-tests of the builds installed as the main game on 2026-12-22 and
23. What the owner reported: only locked achievements in the first
list (hence the groups, the larger badges and the share earned), and
View on RetroAchievements opening Chrome at the right page. The owner
did not say which of the items listed above as not verified were
tried, so they stay recorded as not verified by this work: the
keyboard and the pages on a controller, the watch's pages by hand, an
earned entry's look, how the real set divides among the missions, and
the real badges' files.

**An unlock's pop-up is green (2026-12-23, the owner's request):** the
strip on its left and its heading are `b8de86`, the green the login
summary and "active again" already had (the Suspend Points notice's).
It was gold, `f5c842`, which the owner found too near the amber of the
fair-play pause (`ffb347`). The pop-up for the whole set completed
keeps the gold; the other kinds are unchanged (`sAccent`,
`port/src/port_ra_game.c`). A colour of an existing panel: no triangle
or draw call changed, and nothing was timed. Checked by a hidden run of
the test build against the stand-in server, whose pictures show the
login summary and an unlock with the same green strip and heading; the
stand-in server check passes over its four runs, and the Windows build
has no warning with the test switch. The 64-bit gate over the two trees
that compile the file (the switch and the study switch on) compiled 500
and 498 files with none failed and no narrowing. The owner saw the
picture and said to commit it.

**The list's badges stand apart (2026-12-23, the owner's request):** a
badge beside an entry is 32 units, not 36, and is centred on the
entry's two rows, so the badges of two short entries have 8 units
between them where they had 4; the text stays where it was
(`PORT_SHEET_RA_BADGE`, `PORT_SHEET_RA_INDENT`, `src/game/front.c`). A
gap that is not a whole row would need the folder's rows placed
unevenly, and a blank row between entries would cost a third of a
screen's entries. Checked by a hidden picture of the test build against
the stand-in server, a page of five entries of two rows each: every
badge clear of the next, level with its title and description. The
same triangles and draw calls, over a smaller area; nothing timed. The
Windows build has no warning with the test switch. The owner saw the
picture and said to commit it.

**Validation (an achievement's title opens its page, 2026-12-23):**

- `bash scripts/port/test_ra_menu.sh` passes at 32 and 64 bits with the
  achievement's address: its form, the largest number, none for
  achievement 0 and none for too little room.
- `bash scripts/port/test_ra_client.sh` passes at 32 and 64 bits, with
  a stand-in for the browser: on a group's page the titles are links
  and no other line is; a press asks for
  `https://retroachievements.org/achievement/7201` with no name and no
  token in it, and a press on another line asks for nothing; the title
  under the cursor says "Opened in your browser" or "No browser could
  be opened", and says its own words again once the cursor has been on
  another title or another page is laid out; where no browser can be
  asked no title is a link. `test_ra_play.sh` and
  `test_harness_widths.sh` pass.
- The changed files pass the clang syntax check with `-Wall -Wextra
  -Werror` (emsdk 6.0.13).
- A hidden picture of the test build against the stand-in server, the
  General page with the cursor parked on the first title
  (`GE_CURSOR=150,80`): the title has the folder's highlight bar and
  the help line reads "Opens this achievement's page on
  retroachievements.org in your browser." The page is otherwise as it
  was. `scripts/port/ra_stub_server.py` passes over its four runs.
- **Not pressed in a run:** a press opens a browser on the owner's
  desktop, so the press itself, the words the title then shows, and
  moving between titles with a keyboard and a controller are the
  owner's to try. Whether RetroAchievements serves an achievement's
  page at this address could not be read from here: the site answers
  an automated request with its bot check (HTTP 403), which a browser
  passes. It is the first thing a press shows.
- The 64-bit gate in the goldeneye image: CI's three trees compiled 403,
  454 and 452 files with none failed, no narrowing, the 3 allowed
  unprototyped calls and 121 pointer-only types; the two trees with the
  switch and the study switch on compiled 500 and 498 with none failed,
  no narrowing and only the two allowed unprototyped calls.
  `lp64_casts.py check` (24 allowed), `lp64_overlays.py check
  --no-defects` and `test_lp64_overlays.py` pass: the title's words
  after a press come through the folder's label lookup, so no cast was
  added.
- The Windows build has no warning with the switch off, on, and on with
  the test switch.

**Tried by the owner (2026-12-23, achievement links):** on the installed
build of `0460bc5f` the owner pressed achievements' titles and reported
that the links work: the browser opened each achievement's page on
RetroAchievements' site. That settles what could not be read from here,
that the site serves a page at `/achievement/<number>`. The owner then
asked for the system's hand pointer over every such row, which is
[FORK-138](FORK-138.md).

**The move to the Options folder's top level (2026-12-23):** hidden
pictures of the test build against the stand-in server show the folder's
list with ACHIEVEMENTS as its fourth row, above GET ENHANCED FONTS and
GET HD TEXTURES, in a run folder with neither installed, so both of
their rows show too and the list is at its longest; all six rows are on
the page, the last clear of its bottom edge. (A first build had it as
the sixth and last row, pictured the same way.) The Iron Sights page shows
its six subsections and Reset All Iron Sights, without Achievements.
`settings_placement.py`, `settings_reset.py` and their two tests pass.
The row was not pressed in a run, and the watch's Gameplay page was not
pictured: three earlier hidden runs could not open the watch.
The stand-in server check passes. The 64-bit gate passes on CI's three
trees (404, 455 and 453 files, none failed, no narrowing, 3 allowed
unprototyped calls, 121 pointer-only types) and on the two trees with
`GE_RETROACHIEVEMENTS` and `GE_RA_STUDY` on (501 and 499 files, none
failed, no narrowing, only the two allowed unprototyped calls);
`lp64_casts.py check`, `lp64_overlays.py check --no-defects` and
`test_lp64_overlays.py` pass. The Windows build has no warning with the
switch off, on, and on with the test switch.

**After Iron Sights moved too (2026-12-23, [FORK-044](FORK-044.md)):**
the folder's list is Gameplay, Control, Audio Visual, Iron Sights,
Achievements, then the two Get rows; a hidden picture of the test build
shows all seven on the page. The watch's logged-out Account page and the
log line for a refused login said "Options, Gameplay, Iron Sights,
Achievements", which the move of the Achievements page had made wrong:
they say "Options, Achievements" (`port/src/port_ra_pages.c`,
`port/src/port_ra_client.c`), and `scripts/port/test_ra_menu.c` expects
the page's longest form to take six of its seven lines.

**The other platforms (owner decision, 2026-12-23).** The plan had the
desktop builds first and macOS, Apple TV and the browser after the
release. The owner moved macOS and Apple TV before it and added a run of
the 64-bit desktop builds; the plan's decisions 2 and 3, its milestones
and its status table say so. Documentation only: no game code, build or
render changed. What each build had on that day, from reading the code:

- **Windows x64 and Linux** compile with the switch on (the 64-bit gate's
  two extra trees) and have never been run with it. The map answers by
  member name, so its answers should be the 32-bit build's, and nothing
  has compared them. That is RA-X64, done the same day: "Validation
  (RA-X64)" below.
- **macOS** uses Linux's request code (`port/fast3d/enhanced_fonts_http.cpp`
  loads the system's libcurl), POST included. `CMakeLists.txt` refuses the
  switch for an Apple tree, and the login file has no place there yet.
  That is RA-MAC, built and checked the same day: "macOS (RA-MAC)"
  below, which found the login file needed no place made for it.
- **Apple TV** has its own request code (`port/src/port_tvos_http.m`),
  which only downloads and sends a fixed User-Agent, and its store
  (`port/src/port_tvos_store.m`) does not list the login file. That is
  RA-TV.
- **The browser build is not supported for now.** A page on another site
  cannot read RetroAchievements' answers. One probe from the owner's
  machine, a `gameid` request to `dorequest.php` that needs no login,
  sent with another site's `Origin`: the answer came (200, JSON) with no
  `Access-Control-Allow-Origin`, and an `OPTIONS` pre-check was refused
  with 422. So a browser would send the request and keep the answer from
  the game. RetroAchievements allowing the game's site would lift that
  and is theirs to grant; a relay of the fork's own would carry every
  player's login token and is refused. Whether a browser lets a page set
  the User-Agent RA knows a client by was not tested. Nothing was built.
- The build also has an Xbox switch (`GE_XBOX`). The owner named no
  milestone for it, and the achievements switch goes on refusing it.

**Validation (RA-X64, 2026-12-23): the 64-bit Windows and Linux builds
run.** Until this the switch had only been compiled at 64 bits. Built at
`b2b98af9` (build 1164) with the one change below. Every game run was
hidden and silent (`GE_WINDOW_HIDDEN=1`, `SDL_AUDIODRIVER=dummy`); the
coverage reports stayed local.

- **Builds.** Windows x64 (`build_win64`, MinGW) and Linux x86_64 (the
  goldeneye image, GCC 13) build with `GE_RETROACHIEVEMENTS`,
  `GE_RA_STUDY` and `GE_RA_TEST` on. Each gave one warning in the
  feature's code, which the 32-bit build never shows because its
  warnings are off: `port/src/port_ra_memmap_us.c` defined `ONE` over
  `include/CPPLib.h`'s `ONE()`, which `bondconstants.h` brings in. The
  map now drops the header's macro first (`#undef ONE`), which nothing
  in that file used. That is the one code change of this milestone, and the
  rebuilt Linux tree compiles the file with no warning. The Linux x86_64
  game also builds with the switch and the test switch in the pinned
  release image (Ubuntu 22.04, GCC 11.4: `linux_build.py --arch x86_64`,
  then the two switches), with no warning in the feature's code.
- **The study report on the real set** (`ra_coverage.py`, the owner's
  stored login, spectator mode, nothing sent): Windows x64 at the title
  reports **141 achievements, 0 unsupported**, as
  `IronSights/1164-gb2b98af9c (Windows) rcheevos/12.5`, game 10073; the
  logic cost a mean 125.9 us a frame, 252 us at most, over 58 frames.
  The 32-bit build's report from the same commit is the same file byte
  for byte (107.0 us, 239 us). With Dam loaded (`--stage 33 --frames
  3600`) the x64 build again reports 141 and 0 unsupported; over 1,851
  frames the logic took a mean 148.8 us and 2,390 us at most, measured
  while other runs shared the machine, so no figure to set beside the
  32-bit build's 84 us. That run logged the server's "Unknown Emulator"
  warning, as the 32-bit build does until RetroAchievements knows the
  client. The Linux x86_64 game, run in the container on the offscreen
  video driver with the login file mounted read-only, logged in by its
  token over HTTPS and reports the same 141 and 0 unsupported; its
  report differs from Windows' only in the `client:` line, which says
  `(Linux)`. The task named no report run on Linux; it is the same
  read-only run on a third build.
- **What the map answers, 64-bit against 32-bit.** A scratch runner (not
  committed) gives `GE_RA_STUDY_PEEK` the same addresses on both builds
  and compares each second's answers. The addresses cover every region
  of the map: the vectors, code, data, `g_Props` (15 slots), bss, the
  player data, the first player's record at each level's address, the
  four levels' own records, the stack byte, the three stand-ins (player,
  guards, tile) and three addresses outside the map. The cases are the
  20 missions for 3,000 frames each on the equivalence runner's generated
  route with invincibility on, Dam, Silo, Streets, Control, Bunker 2 and
  Surface again without it so that the guards hurt Bond, and the title.
  - *First pass, the ordinary builds* (`GE_FIXEDTICK=1`, 577 addresses,
    54 runs, all exit 0): 743,176 answers a width; **0 differ in 26
    cases, 63 in Jungle.** A 32-bit video build has no simulation trace
    (the play harness is compiled only into comparison builds), so this
    pass could not show that the two games were in the same state.
  - *Second pass, comparison builds.* `CMakeLists.txt` refuses the
    switch with `GE_COMPARE`; two temporary trees were configured with
    that refusal lifted locally (not committed, and removed) so that
    both widths run in lockstep and write `GE_SIMTRACE`. 599 addresses,
    54 runs, all exit 0, 771,512 answers a width. **In 26 of the 27
    cases the two simulation traces are identical (2,997 lines; the
    title 898) and none of the answers differs.** Jungle's traces part
    at tick 7 (7 rooms drawn against 10), and 64 answers differ at 13
    addresses: six rooms' visit counts, four props' first words, one
    prop's list pointer, one counter in the player data and one guard's
    damage. That is the game playing Jungle differently at 32 bits, the
    special-portal walk [FORK-089](FORK-089.md) records
    ([LP64-006](FORK-089/LP64-006.md)), not the map: with
    `scripts/port/lp64_patches/portal-end-32bit.patch` on the temporary
    32-bit tree, Jungle's traces are identical too and **0 of its
    29,351 answers differ.**
  - By region, the second pass (answers a width over the 27 cases, and
    how many addresses were not zero in some run, so the agreement is
    not of zeros alone):

    | Region | Addresses | Answers | Not zero | Differ |
    |---|---|---|---|---|
    | Vectors | 6 | 7,728 | 4 | 0 |
    | Code | 4 | 5,152 | 3 | 0 |
    | Data | 63 | 81,144 | 27 | 46, all Jungle |
    | `g_Props` | 166 | 213,808 | 126 | 12, all Jungle |
    | Bss | 18 | 23,184 | 4 | 0 |
    | Player data | 36 | 46,368 | 4 | 3, all Jungle |
    | The player's record at a level's address | 112 | 144,256 | 68 | 0 |
    | Streets' jeep | 1 | 1,288 | 1 | 0 |
    | Silo's door | 4 | 5,152 | 1 | 0 |
    | Bunker 2's door | 4 | 5,152 | 2 | 0 |
    | Control's guns | 14 | 18,032 | 7 | 0 |
    | The stack byte | 1 | 1,288 | 1 | 0 |
    | Stand-in: player | 62 | 79,856 | 35 | 0 |
    | Stand-in: guards | 103 | 132,664 | 85 | 3, all Jungle |
    | Stand-in: tile | 2 | 2,576 | 1 | 0 |
    | Outside the map | 3 | 3,864 | never answered | 0 |

  - `raLevelObject` skips its file-offset check at 64 bits, where the
    setup is a converted copy. Each of the four levels' records answers
    in its own level with the 32-bit build's value, not zero (Silo's
    door, Streets' jeep, Bunker 2's door, seven of Control's guns), and
    0 in the other 19 levels and at the title, at both widths. So the
    64-bit build finds the same records without the check. The stack
    byte reads 0 at the title and 1 in every level at both widths.
  - A first trial that ran the 64-bit build in lockstep and the 32-bit
    one free showed 32 differences on Dam (a prop's list pointer and
    the message counter). They were the stepping: with both builds
    stepped alike there are none.
  - **Not covered:** no alarm sounded in any run, so the alarm pointer
    was compared only as 0; two more members of Silo's and Bunker 2's
    doors read 0 throughout; a run is 50 seconds of a generated route,
    one player, sampled once a second; and no achievement has been
    earned on a 64-bit build.
- **Linux.** In the goldeneye image `test_ra_memory.sh`,
  `test_ra_client.sh`, `test_ra_play.sh` and `test_ra_menu.sh` pass at 32
  and 64 bits, and `test_http_transport.sh` passes.
  `scripts/port/ra_stub_server.py` against the x86_64 game on
  127.0.0.1 passes all four of its runs (the password typed and carried
  in a POST body, the token with pings and rich presence, the Enemy
  X-Ray pause, the `GE_INVIS` switch), with a User-Agent that says
  `(Linux)`: the first use of Linux's request code for a POST. That run
  is plain http; HTTPS on Linux was used by the report run above.
  The release-image build passes the same four runs when run in the
  development image; the release image is for building and cannot open
  a window (it has no EGL library), so the game does not start there.
  **Not run on Linux:** anything on a real display or GPU
  (the container has the offscreen driver only), play, a Steam Deck, a
  login typed by hand, the 32-bit Linux game with the switch (one
  attempt was misconfigured and was not pursued), aarch64, and the
  package check with the switch on.
- **An award request that fails** (the 32-bit Windows test build against
  the stand-in server, made to fail `awardachievement`; no fix built, as
  asked). rcheevos sends again at once, then after 1, 2, 4, 8, 16 and 32
  seconds, and goes on while the game runs.
  - *The server answers 503 for 40 seconds:* attempts at 1.4, 1.5, 2.5,
    4.5, 8.5, 16.5 and 32.6 s fail and the one at 64.6 s is accepted.
    The player sees the unlock pop-up at once, as earned (the runs were
    silent, so the sound was not checked); after the second failure the
    red-titled notice "No connection / An unlock is waiting and will be
    sent again."; then nothing until
    "Connected again / Every waiting unlock has been sent." The log has
    `an unlock could not be sent; it will be sent again` and `every
    waiting unlock has been sent`.
  - *The connection is closed for 20 seconds:* the same, accepted at
    32.5 s on the seventh attempt.
  - *The server never accepts, and the game is closed after 50
    seconds:* nothing in the run folder holds the waiting unlock, and
    the next run sends it only after the achievement is earned again.
    **An unlock still waiting when the game closes is lost.** The pop-up
    has already told the player it was earned, and the game says nothing
    on the way out. Whether to keep waiting unlocks across runs, or to
    say so at exit, was the owner's: it stays as it is (decision,
    2026-12-23, below).
  - A player back online waits for the next attempt before "Connected
    again" shows: up to 32 seconds at the end of the first run.
- **The achievements that read a prop or guard slot by its number are
  5, not 13.** The report's lines give 2 `g_Props` slots read by 3
  achievements (Aztec's "Well, Here's To Us" 49052 and "The Glass Door
  Trick" 49053, Surface 2's "Hatching A Plan" 48993) and 10 references
  to guard slots that belong to 2 more (Frigate's "The Negotiator"
  48991, six slots; Train's "Xenia Onabottom" 49010, two). The "3 and
  10" recorded under RA-002 counted achievements and then references;
  the text above is corrected. What moves those slots, from runs of the
  64-bit comparison build on those four levels with one setting changed
  at a time against Original (`dead_bodies_kept=0`, the rest default),
  the second set with `GE_DEAD_BODIES_KILL=120` killing the nearest
  guard every two seconds:
  - **Reinforcements at 2 or 5 renumbers the level's own props from the
    first second.** Aztec's and Surface 2's slots hold another prop or
    none, so those three achievements read something else for the whole
    mission. The cause is in `port/src/port_reinforcements_game.c`:
    `addStageProps` puts the stage's added props on the head of the free
    list, so the setup's props are taken from the added block first and
    not from slot 0. Adding them at the list's tail would keep the
    console's numbers; it is not changed here, because it alters what a
    Reinforcements stage's records hold (suspend images, the
    equivalence runner's `all` cases) and the owner's decision below may
    make it unnecessary. The guard slots Frigate and Train read are the
    same at load at every setting tried. In play, on Train with kills,
    21 of the 51 guard slots looked at held a different guard at some
    time, as spawned guards took freed slots.
  - **Visual Dead Bodies Kept at 1 (the default) or 4** leaves every
    slot read by number as at Original, at load and through these runs.
    It adds guard slots, which answer 0 where Original gives no answer,
    and a kept body goes on holding its slot, so a guard spawned later
    takes another: on Frigate a spawned guard took slot 47 where
    Original gave it slot 0, whose number read in that second as a
    freed slot's does.
  - **Explosive Rounds at Visual** leaves the slots read by number as at
    Original; 2 to 5 of the 66 slots looked at held something else at
    some time on three of the four levels, each blast and its smoke
    taking free props.
  - **Unlimited Explosions** (upstream's setting, on by default: 100
    explosions at once for the console's 6) can hold more props at once.
    Read from the code, not run.
  - Ammo, tracers and the other drawn-only settings take no props or
    guard slots.
  - **The fair-play list** (`port/src/port_ra_fairplay.c`) has none of
    these: of Reinforcements it lists only the debug switches
    `GE_REINFORCEMENTS_EVERY` and `GE_REINFORCEMENTS_FORCE`, and of
    Explosive Rounds only Explosive. The list is unchanged. **For the
    owner:** whether Reinforcements above Original pauses achievements
    (it changes the difficulty as well as the numbering), or its props
    are renumbered as above and it stays; and whether Visual Dead Bodies
    Kept, Explosive Rounds at Visual and Unlimited Explosions, which
    left the five achievements' slots alone in these runs but change
    which slot a later guard or prop takes, are left as they are.
- **The 64-bit gate and checks for the one-line change:** in the
  goldeneye image CI's three trees compiled 405, 456 and 454 files with
  none failed, no narrowing, the 3 allowed unprototyped calls and 121
  pointer-only types; the two trees with the switch and the study switch
  on compiled 502 and 500 with none failed, no narrowing and only the
  two allowed unprototyped calls. `lp64_casts.py check` (24 allowed),
  `lp64_overlays.py check --no-defects` and `test_lp64_overlays.py`
  pass, and the four RA harnesses pass at both widths with the change.
  The Windows x64 tree was not rebuilt after the change; the gate's
  MinGW x64 tree with the switch compiles the file.
- **For the owner's play-test** (each by what the player does; no one
  has earned one of these kinds of row in play):
  - A record only one level has: Silo, open the silo roof in the room
    opposite the entrance of section 4-K2 on Secret Agent (48987);
    Streets, destroy the jeeps blocking the exit with the tank on 00
    Agent (49006); Control, destroy 5 drone guns without losing 2 pips
    of health on 00 Agent (49032); Bunker 2, complete objectives A, B
    and C before letting Natalya out on Secret Agent (48996).
  - The alarm pointer: Surface, set off the alarm and then complete the
    mission on Secret Agent (48969).
  - The stack byte: Dam without an alarm on Secret Agent (48960, which
    reads the alarm pointer too); Dam, install the modem having killed
    one enemy on 00 Agent (48961); Facility without killing a scientist
    on Secret Agent (48963). One as the first level of a session and one
    after a return to the menu.
  - The five that read a slot by number, above, once with those
    settings at Original and once with the owner's usual settings.
  - Recorded earlier as not verified: Suspend Points with a set loaded
    (32-bit Windows; the 64-bit builds have no Suspend Points), the
    login keyboard and the pages on a controller, the watch's pages,
    the Achievement Challenges control on a controller, several
    challenge marks at once. New here: an unlock with the network off,
    then on again; and one left waiting at exit.
- **Removed afterwards:** `build_win64`, the temporary comparison trees,
  the Linux trees and the run folders. The worktree's own `build_win`
  had the study and test switches on for the comparison and the award
  runs; `worktree_build.py` then rebuilt it with the main tree's options
  (the switch off), and it was not installed anywhere.

**Reinforcements pauses achievements (owner decision, 2026-12-23).**
RA-X64 found that a mission loaded with Reinforcements above Original
numbers its own props differently, so the three achievements that read a
prop by its number read another prop, and that the setting was not on
the fair-play list. Asked whether it should pause achievements or have
its props renumbered, the owner chose the pause. Reinforcements
([FORK-081](FORK-081.md)) itself is unchanged.

- `portRaFairPlay` (`port/src/port_ra_fairplay.c`,
  `port/include/port_ra_fairplay.h`) has a seventh setting and reason,
  named last: `PORT_RA_FAIR_REINFORCEMENTS`. `portRaGameFairInput`
  (`port/src/port_ra_game.c`) sets it while the setting is above
  Original or the mission in play was loaded above Original
  (`portReinforcementsStageLevelNow`). The setting changes from the next
  mission, so a mission loaded with it stays paused after the setting
  is put back, and one loaded at Original pauses as soon as the setting
  is raised, as the other settings do.
- The notice is "Reinforcements is on" with its own second line, "Set
  it to Original and start a mission to earn achievements.", since
  turning it off does not lift the pause at once. As with the others it
  shows when the pause begins and again as each mission starts.
- Visual Dead Bodies Kept, Explosive Rounds at Visual and Unlimited
  Explosions stay off the list: they left the five slot-number
  achievements' slots alone in RA-X64's runs.
- The play-test list changes with this: the Aztec and Surface 2
  achievements that read a prop by number need trying only with
  Reinforcements at Original, and a new line asks for a mission at
  Relentless (the notice at its start, no unlock), then Original set
  from the watch (still paused), then the next mission (active again).
- **Validation:** `test_ra_play.sh` has the new reason (alone, with
  Explosive Rounds at Visual, behind Ludicrous Sprint, and its notice's
  two lines) and passes with `test_ra_client.sh`, `test_ra_memory.sh`
  and `test_ra_menu.sh` at 32 and 64 bits; `test_harness_widths.sh`
  passes. `scripts/port/ra_stub_server.py` has a fifth run, with
  `reinforcements=2` in its `midas.ini`: against the 32-bit Windows test
  build, hidden and silent, the session starts, the log says
  `achievements paused: Reinforcements`, nothing is awarded, and all
  five runs pass. A hidden picture of that run shows the pop-up
  "Achievements paused / Reinforcements is on" with the second line
  wrapped onto two lines inside it. The 64-bit gate in the goldeneye
  image: CI's three trees compiled 405, 456 and 454 files with none
  failed, no narrowing, the 3 allowed unprototyped calls and 121
  pointer-only types; the two trees with the switch and the study
  switch on compiled 502 and 500 with none failed, no narrowing and
  only the two allowed unprototyped calls. `lp64_casts.py check`,
  `lp64_overlays.py check --no-defects` and `test_lp64_overlays.py`
  pass.
- **Not run:** a mission loaded above Original with the setting then
  put back, the one case only the latched level catches: a run that
  starts a mission without the menus is a debug switch's pause or a
  harness run with no client, so it is the owner's to play. No 64-bit
  build was run with this change; the gate compiles it.

**An unlock lost at exit stays as it is (owner decision, 2026-12-23).**
RA-X64 showed that an unlock whose request keeps failing is sent again
for as long as the game runs and is lost if the game closes first, so
the achievement must be earned again. Asked whether to keep such an
unlock for the next run, the owner chose to leave it. The session's
recommendation, which the owner took, gave two reasons: it takes an
outage that lasts until the player quits, and keeping it would mean a
file of unlocks the game sends later. Nothing was built, and the game
says nothing at exit. Documentation only.

**macOS (RA-MAC): built and checked on the Mac (2026-12-23), and marked
done by the owner after two sessions of play (2026-12-24).** Designed
with the owner on 2026-12-23: Mac
first and Apple TV after it, nothing new written for the Mac, and CI's
existing video tree given the switch. On an Apple M4 Max, macOS 27.2.1,
Apple clang 21.0.0, from a worktree's own `build/mac` trees. Every game
run was hidden, silent and kept to a folder of its own.

- **What changed.** `CMakeLists.txt` refused the switch for every Apple
  tree; it now refuses an Apple TV tree (`CMAKE_SYSTEM_NAME` `tvOS`) and
  takes a macOS one, and `scripts/port/test_tvos_cmake.py` holds both by
  configuring. No file under `src/` or `port/` changed: the request code
  (`port/fast3d/enhanced_fonts_http.cpp`, the system's libcurl), the
  map, the pages, the login keyboard and the name the client gives the
  system (`RA_OS` in `port/src/port_ra_client.c`, already `macOS`) were
  there.
- **The login file needed no place made for it.** The plan had named
  `port/src/port_macos_data.c`. The game makes `Data/RetroAchievements`
  under its root itself (`port/src/port_ra_login.c`), and a bundled
  game's root is `~/Library/Application Support/Iron Sights`
  (`portInitRootDir`); the file is no default the package carries, so
  `portMacSeedDefaults` has nothing to add. A one-off run (a scratch
  script, removed afterwards and not committed, so this result is not
  one a reader can run again) put the test build in a stand-in bundle
  (`macos_platform_cases.make_bundle`) with a home of its own and
  logged in against the stand-in server: the root was that home's
  `Library/Application Support/Iron Sights`, the login file was there
  with mode 600 in a folder of mode 700, three badges were kept beside
  it, nothing was written beside the executable, and the password was
  in no file of the run.
- **The two ROM tools on a Mac.** `scripts/port/ra_stub_server.py` and
  `scripts/port/ra_coverage.py` started the game with
  `GE_WINDOW_HIDDEN=1` alone. On a Mac each run now also gets
  `SDL_VIDEODRIVER=cocoa`, `SDL_MAC_BACKGROUND_APP=1` and a `HOME` and
  `GE_ICON_CACHE_DIR` inside its run folder (`run_environment`), set
  last so that nothing given to the run overrides them, and `--env` may
  not name those five (`refused_env`). On every host a run is given no
  `GE_DATA_ROOT`, inherited or by `--env` (`launch_environment`): an
  absolute one takes the game's root from the run folder, where the
  tools' checks read and where a Mac's run must stay. The review of
  this change found that gap; a rerun of the five runs with a decoy
  `GE_DATA_ROOT` inherited passed and left the decoy empty. Off Windows
  the two login runs check that the login file is mode 600 in a folder
  of mode 700 (`login_private`); that check has run on the Mac only,
  not yet on Linux. The tool's pattern for a well-formed
  User-Agent takes `(macOS)`: the first Mac run passed every check but
  that one. `ra_coverage.py` keeps a Mac's report in
  `build/mac/ra-study` and has no default `--login` there, since a
  bundled game's login is in the player's folder, which no automated
  run reads: it takes the file of the development tree the owner
  logged in from. Apart from the mode check, the dropped
  `GE_DATA_ROOT` and the wider pattern, other hosts' runs are as they
  were. `scripts/port/test_ra_stub_server.py` (new, 30 tests, no ROM) holds
  these and is named in the workflow's test list.
- **CI.** The `macos-arm64-tests` job configures its video tree with
  `-DGE_RETROACHIEVEMENTS=ON`, so Apple clang compiles the client and
  the gate and the narrowing check read it, with no tree added. The
  release tree (`macos_build.py`) is built without it until RA-005, so
  CI builds both. `scripts/port/test_package_macos.py` holds the Mac
  packager's refusal of a `GE_RA_TEST` tree, which it shares with
  Linux's (`refuse_comparison_build`). The job has not run with this
  change as this is written.
- **Checked on the Mac.** The figures are from the runs made after the
  change was rebased onto `main`'s FORK-141 commit, at `52294528`; the
  same checks had passed before it.
  - Three trees, each built in under ten seconds: headless, video with
    the switch, and one with the switch, `GE_RA_TEST` and
    `GE_RA_STUDY`. No warning in the client's or rcheevos' files; the
    link check reports 702 weak references and 0 strong.
  - `lp64_diagnostics.py gate`: 409, 498 and 499 files compiled, none
    failed. `narrowing --check`: 33 narrowings in 19 files, all
    allowed, as before. `lp64_boot.py --expect-run` ran 600 frames
    headless. `test_macos_host.sh` passes.
  - `macos_harnesses.sh`: 69 passed, 2 skipped by name, 0 failed, among
    them `test_ra_client.sh`, `test_ra_memory.sh`, `test_ra_play.sh`,
    `test_ra_menu.sh` and `test_http_transport.sh`.
  - `ra_stub_server.py --exe build/mac/ra-test/IronSights`: all five
    runs pass in 54 s, as
    `IronSights/1175-g522945285 (macOS) rcheevos/12.5` on every
    request. The password run sent 11 requests (the login with the
    typed password in its POST body, the set, the session, the badges,
    two awards), the token run 9 with its ping, the Enemy X-Ray and
    Reinforcements runs 6 each with no award, and the `GE_INVIS` run 5
    with no session. That is the first POST by the Mac's request code.
  - The 20-mission smoke on the switch-on tree
    (`audit_buffers.py --mission-smoke`, 1,800 frames each, hidden): 20
    `PASS` in 152 s, with no `ge: late load:` line.
  - The newest modification time under the real
    `~/Library/Application Support/Iron Sights` and the icon cache
    beside it was the same after the runs as before them.
- **The Linux gate, for the build edit.** In the aarch64 container (GCC
  13.3), in three temporary trees under the worktree's `build/lp64`,
  removed afterwards: the headless and video trees and a third with the
  switch and the study switch compiled 405, 456 and 502 files with none
  failed, with no narrowing, the 3 allowed unprototyped calls and the
  24 allowed truncating casts; `lp64_overlays.py check --no-defects`
  passes. `compare_win32.py`, which the rules ask of an edit to a
  shared file, was not run: the edit is a comment and a condition that
  reads the same for a Windows tree (`APPLE` was false there and the
  system's name is not `tvOS`), and no C or C++ file changed.
- **Not run, and why.** The late-load audit: a harness run never starts
  the client, and nothing loads at a different time on a Mac. A
  benchmark and the hand gallery: no drawing or per-frame code changed.
  The study report against the real set: it uses the owner's login,
  which this Mac does not have until the owner logs in, and needs the
  owner's say.
- **Not covered by any run:** HTTPS to RetroAchievements through the
  Mac's libcurl (the stand-in server is plain http; the Mac's font
  downloads use the same code over HTTPS); the real set on a Mac; a
  login typed by hand on the on-screen keyboard; play, and an
  achievement earned; View on RetroAchievements, which leaves the game
  for the browser, and the pointer over the game afterwards, in a
  window and in fullscreen; a controller; and a real bundle with the
  switch on, which no release tree has until RA-005. The 64-bit map was
  compared on Windows x64 and read on Linux x86_64 (RA-X64); on arm64 it
  has been compiled and has met the stand-in set's two addresses,
  answering the one in the map and refusing the one in the heap as
  every build does, nothing more.
- **The owner's list on the Mac.** From a development tree, whose root
  is its own folder and not the player's: log in from Options,
  Achievements with the on-screen keyboard; earn one achievement on
  Dam; quit, start again and be logged in by the token; open View on
  RetroAchievements in a window and in fullscreen and see the pointer
  hidden over the game on coming back; log out. Then, with the owner's
  say, `ra_coverage.py --exe build/mac/ra-test/IronSights --login
  build/mac/video/Data/RetroAchievements/login.ini`, which should
  report 141 achievements and 0 unsupported.
- **The owner's two sessions on the Mac (2026-12-24).** From
  `build/mac/video`, fullscreen, with a keyboard, a mouse and a
  DualSense, in a build of the code with [FORK-142](FORK-142.md)'s
  keyboard. Read from what the game printed, which the owner passed
  on: the last 1,000 of the first session's 1,045 lines and all of the
  second's.
  - **Login by password** (first session) succeeded against the real
    server, as `(macOS) rcheevos/12.5`: the first HTTPS request to
    RetroAchievements by the Mac's libcurl. The output has the user's
    name and the words "with password", and neither the password nor
    the token.
  - **The set.** The game was identified and the set read: 141
    achievements, 3 unlocked earlier, 0 unsupported by this build, with
    its rich presence script. All 161 badge pictures were made ready.
  - **Three unlocks.** Dam on Secret Agent, completed in 109 s. Two
    challenges began, and at the mission's end three achievements were
    awarded; the server acknowledged each. The output has a pop-up line
    for each, and no hitch line at the unlocks. Each acknowledgement
    gave the new score as 18, after 13 at the login and three unlocks
    of 5 points; the second session's login gave 28 and 6 unlocked, so
    the server had counted all three.
  - **No late load during the mission.** Every `ge: late load:` line
    read was in the menus (stage 90), ten of the first session's before
    the client had started; they were not compared with an earlier
    build. The second session, whose client started at boot, has 25 ms
    hitch lines through the intro; so has the first, 38 of them before
    its client started.
  - **The login file** was there after the first session with mode 600,
    in a folder of mode 700, with 161 files in `Badges`. A session
    checked that it exists and its mode, never its contents.
  - **Login by the token** (second session): the client started at
    boot, logged in "with token" and read the set again.
  - **View on RetroAchievements**, twice, in fullscreen: an
    achievement's page and the game's page, each logged as opened. The
    first cost one frame of 310 ms in the menus, 286 ms of it inside
    `SDL_OpenURL` (`port/src/port_ra_site.c`), and the sound queue ran
    dry once with a gap of 294 ms between pumps; the second cost a
    frame of 39 ms. Not changed: it happens as the player leaves for
    the browser.
  - **Logout.** The client logged the user out and unloaded the game,
    and `login.ini` was gone afterwards; the badge pictures stay.
  - **The owner's word (2026-12-24):** typing and paste both worked in
    the login keyboard ([FORK-142](FORK-142.md)).
  - **Marked done by the owner (2026-12-24)** with these not reported,
    none of them in the output: what was seen on screen at the unlocks,
    the pointer over the game after the browser, and View on
    RetroAchievements in a window. The study report was not run; it
    needs a stored login, which the logout removed, and both sessions
    printed the figures it was expected to give (141, 0 unsupported).
- **For RA-TV.** `RA_OS` is `macOS` under `__APPLE__`, so an Apple TV
  build would name the wrong system to RetroAchievements until it has
  a name of its own, and the stand-in tool's pattern refuses `(tvOS)`
  until then (a test holds that).

**Four more settings pause achievements (owner decision, 2026-12-23).**
The Challenges page ([FORK-141](FORK-141.md)) raised which of the fork's
settings should pause. The owner's rule had been that a setting pauses
when it plays the game for the player; it now also covers one that makes a
mission easier than the original beyond what was already allowed (ADS,
sprint, leaning, Suspend Points, the original's cheats). A setting that
makes a mission harder never pauses.

- **ADS Aim Assist** ([FORK-109](FORK-109.md)) pauses at Aimbot, which
  locks onto anyone on screen; Light to Heavy do not.
- **Reload Speed** ([FORK-071](FORK-071.md)) pauses at 2x and faster and at
  Instant; slower reloads do not.
- **Ammo Capacity** ([FORK-099](FORK-099.md)) pauses at 2x, 5x and
  Unlimited, and **Ammo Pickups** ([FORK-135](FORK-135.md)) at 2x and 5x;
  less ammo, None included, does not.
- **The two ammo settings hold for the mission**
  (`port/src/port_ra_hold.c`, `port/include/port_ra_hold.h`): ammo taken at
  5x is still carried once the setting is put back, so a mission played
  with either raised at any time stays paused until the next one. Only a
  running client looks, so a mission in which the setting was raised and
  put back before the player logged in is not held. The file's
  memory goes with a Suspend Point (`embed_state_layout.py`), as the ammo
  does, so a point saved with 5x ammo loads paused. ADS Aim Assist and
  Reload Speed lift as soon as they are turned down.
- **Notices:** "ADS Aim Assist at Aimbot", "Reload Speed above Original",
  "Ammo Capacity above Original" and "Ammo Pickups above Original", each
  with a second line that says what lifts it.
- **Left active, on the same discussion:** Knockback, Indestructible Props,
  Headshots Only, Projectile Arc and ADS Bullet Spread, whose default is
  half the original spread, so that pausing on it would pause nearly
  everyone.
- **Allow Noclip ([FORK-072](FORK-072.md)) holds for the mission too**
  (owner decision, the same day): it had lifted at once, so a player could
  fly past half a level, turn it off and go on earning. It is held by the
  setting, whether or not the player flew, and its notice now says "Turn
  it off and start a mission to earn achievements."
- **Damage Cooldown ([FORK-143](FORK-143.md))** joined them later the same
  day (owner decision): above Original it pauses, and holds for the mission
  too, since the health not lost is kept.
- **A check for new settings:** `scripts/port/ra_fairplay_reviewed.txt` has
  a decision and a reason for each setting this fork adds.
  `scripts/port/ra_fairplay.py` (the pre-commit hook and CI) fails when a
  new one has none, when a line names no setting, and when the settings
  marked "pauses" are not the ones `portRaGameFairInput` reads. Nothing
  checked this before, which is how these were missed.
- **Validation:** `test_ra_play.sh` has the new reasons, their
  order and notices, which values count as above Original, and the hold
  (`scripts/port/test_ra_hold.c`); it, `test_ra_client.sh`,
  `test_ra_menu.sh`, `test_ra_memory.sh` and `test_states.sh` pass at 32
  and 64 bits, and `test_ra_fairplay.py` passes. `ra_stub_server.py` has a
  run for each of the four settings and for Allow Noclip: against the 32-bit Windows test
  build each pauses under its own name with nothing awarded, and all ten
  runs pass. Hidden pictures show the four notices whole inside the
  pop-up. The executable's state layout holds `port_ra_hold.c`'s memory.
  The 64-bit gate compiled CI's three trees (406, 457 and 455 files) and
  a video tree with the switch on (503) with none failed, no narrowing
  and the 3 allowed unprototyped calls; `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects` pass. Not run: a mission with a
  held setting raised and put back, and a Suspend Point saved in one,
  since a run that starts a mission without the menus has no client.

**Apple TV (RA-TV): done (2026-12-24). Built and checked in the tvOS
simulator, played by the owner on the Apple TV and marked done by the
owner that day.**
Designed with the owner that day (the plan's "RA-TV - Apple TV"): the
TV's gaps are filled behind the interfaces the other platforms use, and
nothing of the client is written twice. On an Apple M4 Max, macOS
27.2.1, with the tvOS 27.2 simulator (Apple TV 4K, fourth generation).
No run touched the owner's Apple TV.

- **Requests.** The TV's request code only downloaded: a GET with a
  fixed `IronSights` User-Agent that threw an error answer's body away.
  `port/src/port_tvos_http.m` gains `portTvosHttpRequest`
  (`port/include/port_tvos_http.h`): a GET or a POST with the caller's
  User-Agent and content type, the answer's status handed back, and an
  error answer's body kept, since the client reads what the server
  says in a 401 or a 404. One request has 30 seconds in all and 30
  without a byte. `portTvosHttpGet`, the download, behaves as before;
  the two share `runTask` and `newCall`. In
  `port/fast3d/enhanced_fonts_http.cpp` the tvOS branch of
  `platform_request_transport` returns `tvos_request`, which calls it,
  so `portHttpAsync` and the client above it are the code every other
  platform runs.
- **The login survives a purge; a logout does not come back.** tvOS
  may empty the game's folder, and only the store in the app's
  preferences survives that (FORK-123). `Data/RetroAchievements/login.ini`
  joins the store's set as its one private file
  (`kPrivateFiles` in `port/src/port_tvos_store.m`): written back
  with mode 600 into a folder of mode 700, never as an ordinary file.
  The store looks every two seconds and writes back what is missing
  at the next start, so `port/src/port_ra_login.c` tells it at once,
  under `GE_TVOS`. After a login is saved it has the store take it
  (`portTvosStoreFlush`): a game closed within two seconds of a login
  would otherwise lose it at the next purge. A logout has the store
  settle a purge it has not seen yet, and then forget the login by
  name (`portTvosStoreForget`): the file and its stored copy are
  removed under the store's lock, whatever the store's books say of
  them, so that neither a scan nor the next start writes it back and
  a game closed just after a logout does not start logged in again.
  Only a private file can be forgotten this way; a save never is. A
  login the full store cannot take is said in the log and stays in
  the folder. The badge pictures are not stored: they stay in the
  folder and are fetched again after a purge (the owner's design
  decision; the set's 161, 1.03 MB on the Mac, would not fit the
  store's 400 KB beside the saves).
- **The client names tvOS and keeps real time.** `RA_OS` in
  `port/src/port_ra_client.c` is `tvOS` under `GE_TVOS`, so the
  User-Agent reads `IronSights/<build> (tvOS) rcheevos/12.5`. rcheevos
  picks its clock by a preprocessor test that finds no
  `CLOCK_MONOTONIC` for a tvOS target (checked by preprocessing
  `rc_client.c` for both tvOS SDKs) and falls back to `clock()`, which
  counts processor time: its pings and retries would then come late on
  an idle game. On tvOS only, the client is given `portRaRealMs`
  (`clock_gettime(CLOCK_MONOTONIC)`) through
  `rc_client_set_get_time_millisecs_function`. Other platforms keep
  rcheevos' own clock.
- **The build switch** takes an Apple TV tree (`CMakeLists.txt`); it
  still refuses a browser, Xbox, comparison or lab build.
  `scripts/port/test_tvos_cmake.py` holds both by configuring.
- **The stand-in server's runs in the simulator.**
  `scripts/port/ra_stub_server.py` under `tvos_sim.py run` starts each
  run's copy of the game in the simulator (`tvos_sim.launch`), with
  the run's variables as `simctl` passes them and the ROM the host
  named, and ends it there. A simulator run's requests must name tvOS
  (`agent_problems`). A login run now ends when its badges are ready
  (`badges_settled`) and a paused run waits 30 seconds for an unlock
  that should not come (`pause_wait`; 5 on a host): the simulator
  draws about a frame a second, so the awards came before the badges
  and five seconds were five frames. The game there reaches the
  server over plain HTTP on `127.0.0.1` with no allowance in the app:
  App Transport Security does not cover an address given as numbers.
- **CI.** The two tvOS picture trees of the `macos-arm64-tests` job
  are configured with `-DGE_RETROACHIEVEMENTS=ON`, so Apple clang
  compiles the client for the simulator and the Apple TV and each
  link is checked, with no tree added. Nothing of a tvOS tree is
  uploaded. The job ran with this change at 98139b1a and passed, as
  did the rest of that release run and the browser run.
- **Checked on the Mac and in the simulator.**
  - `test_tvos_http.sh`: the download's 8 cases and 12 new ones for
    the request form (a POST's agent, type and body; an empty POST; a
    GET with the caller's agent; no agent; a 401, a 404 and a 503 as
    answers with their bodies; a closed port; a cancel; a sink that
    refuses). Each was seen to fail first, and two faults put in by
    hand (the caller's type overwritten; error bodies dropped) each
    failed their cases.
  - `test_tvos_store.sh` compiles the real `port_ra_login.c` with the
    store; the login's eleven cases are in
    `scripts/port/test_tvos_store_login.m` (new), with the helpers
    both test files use in `test_tvos_store.h`: a login restored
    private, stored at once when saved, gone for good after a logout
    (in the run that saved it, in a later run, after a purge, and
    when the full store had refused it while an older copy was
    stored), the forgetting itself (a copy a purge's recovery put
    back; a save is left alone), back after a purge, a badge not
    stored, and a full store's refusal. Five faults put in by hand
    each failed their cases.
  - `test_ra_client.sh` links a second time with `-DGE_TVOS=1`: the
    agent names tvOS, and `portRaRealMs` follows the wall clock, not
    processor time (`scripts/port/test_ra_client_tvos.c`, new).
    `test_http_transport.sh`, `test_tvos_cmake.py` (14) and
    `test_ra_stub_server.py` (46, no ROM) pass.
  - Three tvOS trees with the switch, each built from clean in about
    8 seconds with no warning in a changed file: the simulator's, the
    Apple TV's, and a simulator test tree. Each link check: 702 weak
    references, 0 strong.
  - `tvos_sim.py run -- ra_stub_server.py --exe
    build/tvos/ra-test/IronSights`: all eleven runs pass in 379 s as
    `IronSights/1191-g2e668c3c9 (tvOS) rcheevos/12.5`: the password in
    a POST body, the token with its ping, and the nine pauses. This is
    the first POST from the TV's request code against a server.
  - In the simulator's app, made from the test tree and installed with
    the ROM, against the stand-in server (a scratch script, removed
    afterwards, so not a run a reader can repeat as it stands). The
    game's root was the app's `Library/Caches/Iron Sights`. A login by
    password left `login.ini` with mode 600 in a folder of mode 700
    and three badges beside it. The first ping came 31.4 s after the
    session began, where rcheevos asks 30.
    With `Library/Caches` emptied while the app was not running, the
    next start logged `ge: store: restored 3, pushed 0, 2266 bytes`,
    logged in by the token with no password asked for, fetched every
    badge again and left the login file private again. After `ra
    logout` and the app ended 0.2 s after the file went, the next
    start made no request in 75 s and had no login file. With a
    session up, 120 s behind another app and back: no request while
    away, one ping 2.4 s after the return and nothing else in the
    minute after. That ping is what shows the real clock in use: the
    app did no work while away, so a clock of processor time would
    have let two more minutes pass before it. No token and no
    password in any log. The app was uninstalled and the staged copy
    with the ROM removed. The login, purge and logout parts were run
    again after the review's fix, below, and passed.
  - `tvos_no_rom.py` on a headless tree and on the app made from the
    switch-on tree: both stop by name without a ROM. `rom_leak.py
    scan`: no ROM in the app.
  - The rest of the Mac's set, at the last commit before the review:
    `macos_harnesses.sh` 70 passed, 2 skipped by name, none failed,
    and again after the review's fix; `lp64_diagnostics.py gate` on
    the Mac's headless tree (412 files) and its video tree (502),
    none failed; narrowing 33 in 19 files, casts 24 in 11 files, all
    allowed; `lp64_overlays.py check --no-defects`, the PERF markers
    and both settings checks pass. In the aarch64 container (GCC
    13.3.0): the gate over `gate` (409 files), `gate-video` (460) and
    a third tree made for this change with
    `-DGE_RETROACHIEVEMENTS=ON` (506), none failed, no narrowing and
    3 calls without a prototype, all allowed. That third tree is the
    one that compiles the shared edits off Apple: `portRaRealMs` is
    built on every platform but Windows and called only on tvOS. The
    container's gate was not run again after the review's fix, whose
    code is all under `GE_TVOS` or in the tvOS store.
  - In the simulator, on a headless tvOS tree, which has none of the
    client's code: `lp64_boot.py --expect-run --frames 600` in 11 s,
    and the 20-mission smoke at 1,800 frames, 20 passed in 152 s. They
    show only that the tvOS build still boots and plays; the smoke at
    10,000 frames was not run, and neither was run on the tree with
    the switch, which draws about a frame a second in the simulator.
- **The review (2026-12-24).** One fresh reviewer read the whole
  change. It found no fault in the five things the plan asked it to
  look at (an error answer with a body, an exit just after a logout, a
  purge while running, a full store, a long spell in the background),
  and one hole by reading: a logout went by the store's own record of
  what it had stored, so a login the full store had refused, with an
  older copy still stored, would have come back at the next start. A
  case showed it (`a_logout_forgets_a_login_the_full_store_refused`
  restored the older login) and `portTvosStoreForget` closed it.
  Also from it: the request fixture's 401 now carries a login
  challenge, and the request form still hands back its status and
  body, as the real server's first use will need; and the stand-in
  tool's cases that start a shell script are skipped off POSIX. Left
  as they are: the request form's 30-second limit has no test, a
  full store's refusal is not checked to be said only once, and a
  URL that is not UTF-8 would raise in `port_tvos_http.m`, which no
  caller can send today.
- **The login keyboard and the remote.** On tvOS the keyboard has five
  rows, with no TYPE WITH KEYBOARD row (FORK-123, TV-003), and
  [FORK-142](FORK-142.md)'s typing never starts there. The remote
  drives it as a controller does: the touch surface is the stick,
  Select is A and Menu is B. It was not walked with the simulator's
  remote: a press there needs the Simulator's window in front of the
  owner's work, and the simulator tree drew 21 game frames in 32 s
  and never left the legal screen. The same walk was run hidden on
  the Mac build instead, with replayed pad input of the remote's
  shape (`GE_INPUTPLAY`, `GE_MENU=zn`, `GE_OSK=user` and `password`):
  two letters, CAPS off and a small letter, SYM and a mark, DEL, the
  masked field, B out of the keyboard and B out of the page, each
  seen in a picture. Two pictures were then taken of the tvOS tree
  itself in the simulator, with no press (`GE_MENU=zn`, `GE_OSK`,
  `GE_OSKTEXT`, `GE_SHOT`; the page came up after about 100 seconds):
  the password keyboard over the Account page, its field masked, and
  the marks' layer, each with the five rows DEL, CAPS, SYM, BACK and
  OK and no TYPE WITH KEYBOARD row. The help lines were checked by
  reading: on tvOS the Achievements page has no View on
  RetroAchievements row, no achievement's title is a link
  (`portRaSiteCanOpen` is 0), and the two login rows' help names no
  key. The real remote on the keyboard is on the owner's list.
- **Not run, and why.** HTTPS to the real server from tvOS: no
  automated run logs in there, so the owner's login is its first use.
  A purge by tvOS itself: the check emptied the folder by hand. The
  remote's own presses on the login keyboard, as above. The Apple TV
  itself: every run was the simulator's, and an install wakes the
  television, so it waits for the owner's say. No benchmark, no hand
  gallery and no late-load audit: a harness run never starts the
  client, no drawing code changed, the client draws nothing new on
  tvOS, and its request thread is the one every platform has.
  `compare_win32.py`: there is no Windows here, and every shared edit
  is inside a tvOS guard or, for `portRaRealMs`, not compiled on
  Windows at all. The stand-in server's runs on a host were not
  repeated with the ROM after its end conditions changed; its tests
  cover the host's path.
- **The scheduled update job (owner decision, 2026-12-24).**
  `scripts/port/tvos_update.py` installs `main`'s tip on the owner's
  Apple TV on Mondays and Fridays. It was to get the switch when the
  owner marked RA-TV done, and has it since that day: its configure
  line carries `-DGE_RETROACHIEVEMENTS=ON` and neither test switch
  (`test_the_build_has_achievements_and_no_test_switch` in
  `test_tvos_update.py`, seen to fail first; 26 cases pass). It
  reaches only the owner's Apple TV, and no release has the switch
  before RA-005. The job runs its checkout's copy of the tool, the
  one from the commit it last built, so the change takes effect one
  install later: the first scheduled run after this commit still
  builds without the switch and replaces the hand-installed build
  with one that has no client, and the run after it, at the next new
  tip, builds with it. The stored login stays in the app's
  preferences throughout and is used again by the next build that
  has the client. No scheduled run with the switch has happened as
  this is written.
- **The owner's list, on the Apple TV:** log in with the remote on the
  login keyboard (the name, then the masked password); the badges in
  the Achievement List; one achievement earned on Dam, with its
  pop-up and sound; the game closed and opened again, logged in by
  the token; the Home screen mid-mission and back; and a logout.
- **The owner's play on the Apple TV (2026-12-24).** The device tree
  (`build/tvos/video-device`, the switch on, both test switches off,
  702 weak references and none strong) was built at 98139b1a, signed
  and installed with the owner's say on an Apple TV 4K (3rd
  generation) as build 1199, over the earlier app. The owner went
  through the list above and reported that all of it worked: this was
  the first HTTPS login to the real server from tvOS and the first
  use of the login keyboard with the real remote. It is the owner's
  report. No log was read from the television, so nothing of this
  session was seen by this work: not the request lines, the store's
  lines, the pop-up or its sound. Still not run: a purge by tvOS
  itself, and a mission of the switch-on build under a harness.

**The release (RA-005): preparation (2026-12-24).** Commits that change
nothing a player meets, ahead of the one that turns the switch on in the
release builds. That commit waits for the owner's word.

- **Licences.** rcheevos' MIT notice was in
  `tools/THIRD_PARTY_NOTICES.txt` only, and no player package carries
  that file: each holds the notices its packager lists by name
  (`LICENSE.txt`, `SDL2-LICENSE.txt`, `Sentry-LICENSE.txt`,
  `Save-Transfer-LICENSE.txt`, `Open-Assets-LICENSE.txt`). A package
  built with the switch on would have carried the library without its
  notice. The vendored `port/third_party/rcheevos/LICENSE` now goes in
  every Windows, Linux and macOS package as `rcheevos-LICENSE.txt`
  (`package_windows.py`, `package_linux.py`, and `NOTICES` in
  `package_macos_checks.py`, which is also the list the bundle's file
  check holds a package to). It is there whether or not the tree has
  the switch: the Mac's check knows a bundle's files without its tree,
  and a list that followed the switch could leave the notice out of a
  package that has the library. So until the switch is on, the packages
  carry the notice of a library they do not hold.
- **A study tree is refused.** The three packagers refused a test tree
  (`GE_RA_TEST=ON`) and took a study tree (`GE_RA_STUDY=ON`), whose
  `ra report` lists what a set reads. With the client about to be in
  releases, `refuse_comparison_build` in `package_windows.py` and
  `package_linux.py` (which `package_macos.py` uses) refuses it too.
- **The Apple TV's app** carries no notice of any library
  (`BUNDLE_FILES`, `scripts/port/tvos_build.py`) and is unchanged: it
  is built by its owner for that owner's television and handed to no
  one, so there is no copy for a notice to go with.
- **Found, and left to the owner:** each package's `LICENSE.txt` sends
  the reader to `THIRD_PARTY_NOTICES.txt` for the bundled code's
  licences, and no package has that file (the browser site does). The
  renderer's MIT notice (Fast3D) is among those only it holds.
- **Checks:** `test_distribution.py` (the Windows zip holds
  `rcheevos-LICENSE.txt`, byte for byte the vendored file; a study tree
  is refused by the Windows and Linux packagers; a tree with the client
  alone is taken) and `test_package_macos.py` (the bundle's list has
  the notice; a study tree is refused), both seen to fail before the
  change. In the goldeneye container `test_package_macos.py` passes its
  72 cases and `test_distribution.py` all but
  `test_every_ci_build_folder_is_ignored_by_git`, which needs a Git that
  can open a linked worktree; on the Windows host that case passes and
  the cases that need Linux's tools do not run. No package was built by
  these checks: CI's packaging jobs are the first to.

**The release (RA-005): built and run with the switch on, before the
owner's word (2026-12-24 and 25).** Done in a worktree whose release
trees' configure lines were changed locally. Only the preparation commit
above was pushed while these ran.

- **The five release trees.** Windows x86 and x64 are configured by the
  `cmake -B build_win` and `cmake -B build_win64` lines of
  `.github/workflows/windows-release.yml`, Linux i686 and x86_64 by
  `game_configure_args` in `scripts/port/linux_build.py`, run in the
  pinned images, and macOS arm64 by `game_configure_args` in
  `scripts/port/macos_build.py`. There is no aarch64 Linux package. The
  Steam Deck's first download is the i686 game.
- **Windows.** The 32-bit game was built three times in the worktree's
  `build_win` (`worktree_build.py`): without the client, with it, and
  with it and `GE_RA_TEST`. With the client it is 42,047,127 bytes
  against 40,258,196, 1.79 MB more (a Debug tree, unstripped, as the
  releases are). The x64 game was built as a test tree and then as the
  release configures it (45,095,551 bytes); neither log has a warning in
  the client's files, rcheevos or `port_http_async.cpp`.
- **Linux.** `linux_build.py` built both trees in `midas-linux-release`
  and `midas-linux-release-x86_64` with the client on and the test and
  study switches off; `package_linux.py` made each tree's archive,
  AppImage and Steam Deck zip, and `test_sentry_linux.py` passes on
  both. Each archive, AppImage folder and Steam Deck zip holds
  `rcheevos-LICENSE.txt`, byte for byte the vendored file, and
  `lib/libcurl.so.4`, which the client's requests need. Neither build
  log has a warning in the client's files. This is the first build of
  the i686 Linux game with the client: RA-X64's one attempt was
  misconfigured.
- **The stand-in server** (`ra_stub_server.py`, all eleven runs: the
  password, the token with its ping, the eight pauses and the debug
  switch) passes with the 32-bit Windows test build, with the x64
  Windows test build, and with the i686 Linux release tree rebuilt as a
  test build in the release image. That last game was run on the
  offscreen video driver in a throwaway copy of the goldeneye image
  given Ubuntu's 32-bit EGL, which the image lacks (the first try
  stopped at "Could not load EGL library"), with the package's own
  `lib` folder ahead of the system's, so with the libcurl the package
  carries. Its requests say `(Linux)`. It is the first run of the i686
  Linux game's client. The x86_64 Linux game was not run again (RA-X64
  ran it).
- **Harnesses,** in the goldeneye image: `test_ra_client.sh`,
  `test_ra_memory.sh`, `test_ra_play.sh`, `test_ra_menu.sh` and
  `test_http_transport.sh` pass at 32 and 64 bits;
  `test_ra_fairplay.py` and `test_ra_stub_server.py` pass.
- **Late loads.** `late_load_audit.py` on Dam, Facility, Runway and
  Control with the HD pack, hidden, on the 32-bit Windows game without
  and with the client: `--compare` finds the same late events in every
  stage (1,545, 736, 383 and 1,333), no shader compiled in play and no
  long frame in either. Run in the order without, with, with, without
  on a quiet machine, the late work was 74.6, 76.8, 74.6 and 74.4 ms on
  Dam, 44.3, 43.4, 44.2 and 41.4 on Facility, 25.6, 24.8, 25.5 and 26.5
  on Runway and 61.9, 61.5, 67.4 and 69.5 on Control: no difference
  beyond the runs' own range. A first pair, run while a container build
  shared the machine, gave the build with the client seven long frames
  and up to three times the late work; the quiet runs did not repeat
  it. An audit is a harness run, which makes no client, so this
  compares the two programs and not a logged-in session. A player's
  launch hashes the ROM once at boot (18 to 23 ms on this laptop in the
  stand-in runs), logged in or not.
- **The 64-bit gate** in the goldeneye image (GCC 13). CI's three trees,
  without the client as CI configures them: 409, 460 and 458 files
  compiled with none failed, `narrowing --check` (0), `unprototyped
  --check` (3, all allowed), `lp64_pointer_types.py check` (121, as
  pinned). Two more trees with the client, Linux and MinGW x64: 506 and
  504 files with none failed and no narrowing. `lp64_casts.py check`
  (24, all allowed) and `lp64_overlays.py check --no-defects` (1,668
  sites, all reviewed) pass on the host.
- **CI's gate trees stay without the client.** Configured with it, the
  two allowlisted checks change for reasons that are not defects.
  `lp64_pointer_types.py check` reports `RaCall`
  (`port/src/port_ra_client.c`), the record a request's callback gets
  back through rcheevos' `void *`, as a new pointer-only type to judge.
  And `unprototyped --check` stops counting `bondview2.c`'s `fabsf`:
  rcheevos' files are compiled with the C library's own `math.h`, which
  on MinGW defines `fabsf` in the header (`value.c`, `operand.c`,
  `memref.c`), so the check takes it for a function the tree defines.
  The client is still compiled at 64 bits by every push: by Apple clang
  in the `macos-arm64-tests` job's gate tree, and by the x86_64 Linux,
  Windows x64 and macOS release builds themselves. (Changed on
  2026-12-26 for the Linux video tree, once `RaCall` was judged: "The
  gate's Linux video tree gets the client" below. The MinGW tree stays
  as described here.)
- **The tools' own tests,** in the goldeneye image with the configure
  lines changed: `test_linux_build.py`, `test_macos_build.py`,
  `test_tvos_update.py`, `test_tvos_build.py`, `test_package_macos.py`
  (72), `test_worktree_build.py`, `test_pose_lab.py` and
  `test_rumble_lab.py` pass, and `test_distribution.py` all but the case
  that needs a Git able to open a linked worktree, which passes on the
  Windows host.
- **Not run.** No Linux package has been started on a real display, a
  GPU or a Steam Deck, with or without the client, by this work or any
  milestone before it. No release-configured game with the client was
  run as a player: the packages' smoke tests are harness runs, which
  make no client, so a real login from a package, HTTPS through the
  libcurl a Linux package carries, and an achievement earned on a
  64-bit Windows or Linux game are all unseen. The macOS package with
  the client can be built only by CI (RA-MAC's sessions were a
  development tree). The link-time check was not run on a tree with the
  client. An update from a game without the client to one with it was
  not played through.
- **The preparation commit's release** (`f2fc9306`, native build 780.2,
  2026-12-25): every job of its CI run passed, the macOS job on its
  second runner. Of the published files, the two Windows zips, the two
  Linux archives, the two Steam Deck zips and the Mac's disk image each
  hold `rcheevos-LICENSE.txt`, byte for byte the vendored file
  (downloaded, read and deleted). The two AppImages were not opened;
  they are made from the folders the archives are.

**The release (RA-005): the switch on (2026-12-26).** The owner read the
report of the runs above and said to turn the switch on in all five
release trees: Windows x86 and x64, Linux i686 and x86_64, macOS arm64.
One commit does it:

- **The configure lines.** `-DGE_RETROACHIEVEMENTS=ON` on the workflow's
  `cmake -B build_win` and `cmake -B build_win64` release lines and in
  `game_configure_args` of `linux_build.py` and `macos_build.py`, each
  pinned by a test (`test_distribution.py`, `test_linux_build.py`,
  `test_macos_build.py`). Neither `GE_RA_TEST` nor `GE_RA_STUDY` is on
  any of them, and the packagers refuse a tree that has either. CI's
  gate trees are unchanged.
- **A worktree build** (`worktree_build.py`) has the client as the
  releases do, so that a build installed for the owner is the game a
  player gets; `--define GE_RETROACHIEVEMENTS=OFF` builds one without.
  Pose Lab and Rumble Lab trees never have it (FORK-113, FORK-129).
- **What a player reads.** `README.md` has a RetroAchievements section
  and each package's `START-HERE.txt` its own: what it is, casual mode
  only, the login at Options > Achievements, the settings that pause,
  and that the browser build has none. `WHATS_NEW.md` has the line under
  2026-12-26, which the game shows after the update (FORK-117). These
  were held back from the preparation commit, so that no package
  described a menu its game did not have.
- **The Linux packages.** Both get the switch. The i686 game, the Steam
  Deck's first download, had never been built with the client before
  this milestone; its evidence is the build, the package, the smoke
  test and the stand-in server's runs above, all in a container. No
  Linux package has run on a real display.
- **Left to the owner.** The message to RetroAchievements' RAdmin with
  the User-Agent (`IronSights/<build>-g<commit> (<OS>) rcheevos/12.5`,
  the OS one of `Windows`, `Linux`, `macOS`, `tvOS`): until they list
  the client, a session may open with their "Unknown Emulator" notice,
  and casual unlocks are still awarded. The answer on issue 19. Both
  were done later that day ("Validation (RA-005)" below).

**Validation (RA-005): the release with achievements (2026-12-26).** The
switch-on commit is `ecbf40e3`. Two documentation pushes by another
session followed it within two minutes and cancelled its CI run, so the
release that first has the client is the one built from `969b393c`, which
contains it: native build 784.1 (`build-784.1-969b393ce1b0`, build
number 1206).

- **Before the commit,** with the entry's and the plan's last edits in:
  the worktree's pre-commit hook (no finding), `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects` on the host; in the goldeneye
  container the four `test_ra_*.sh` harnesses and
  `test_http_transport.sh` at 32 and 64 bits, `test_ra_fairplay.py`,
  `test_ra_stub_server.py` and the build and packaging tools' tests; and
  the 64-bit gate over CI's three trees (409, 460 and 458 files, none
  failed, no narrowing, 3 unprototyped calls allowed, 121 pointer-only
  types as pinned) and over two trees with the client (506 and 504
  files, none failed, no narrowing). `test_distribution.py` fails one
  case on Windows, which needs Linux's tools, and
  `test_fork_inventory.py` and `test_distribution.py` fail five in the
  container, whose Git cannot open a linked worktree; each of those
  passes on the other host.
- **CI** (run 51979602649): every job passed, the macOS job on its first
  runner, and `publish` ran. The browser run passed too. This is the
  first build of the macOS package, and of any release tree by CI, with
  the client.
- **The published files,** downloaded, checked against their
  `SHA256SUMS` files, read and deleted: the two Windows zips, the two
  Linux archives, the two Steam Deck zips and the Mac's disk image.
  Each holds `rcheevos-LICENSE.txt`, byte for byte the vendored file
  (in the Mac's app, under `Contents/Resources`), each `START-HERE.txt`
  has its RetroAchievements section, and each game holds the client's
  strings (the User-Agent's `rcheevos/` and the server's name). The
  Linux and Steam Deck packages carry `lib/libcurl.so.4`. The Windows
  games are 42,036,375 bytes (x86) and 45,102,927 (x64). The two
  AppImages were not opened; they are made from the folders the
  archives are. The release's notes quote the `WHATS_NEW.md` line.
- **Not run,** as before the switch: no published package was started.
  A login from a package, HTTPS through a Linux package's libcurl, an
  achievement on a 64-bit Windows or Linux game, the Mac package with
  the client, any Linux package on a real display or a Steam Deck, and
  the update from a game without the client to one with it are all
  still unseen. The first player's or the owner's session with a
  downloaded build is the first of each.
- **The answer on issue 19** was posted the same day, on the owner's
  word, from the draft the owner had read: the release, the login, casual
  mode only, the settings that pause, no achievements in the browser
  build, and the "Unknown Emulator" notice.
- **The message to RAdmin** was sent by the owner the same day, as an
  on-site direct message, the one channel RetroAchievements' page for
  ports names: the client name `IronSights`, the User-Agent's form with
  its four operating systems, and the repository's address. This work
  drafted it and did not send it. No reply had come as this was
  written, so a session may still open with the "Unknown Emulator"
  notice until RetroAchievements lists the client; nothing in the game
  changes when they do.

**The two Surfaces and the two Bunkers told apart (2026-12-26).** The
owner, playing the Bunkers, found each one's page of the Achievement
List holding the other's achievements as well.

- **The cause.** The reading took "Surface" or "Bunker" with no number
  after it as both of its missions. The real set (a study build's
  report run, 162 entries with the server's notice) names those four
  missions in 30 descriptions, four ways: I or II after the name (11,
  read rightly before); "the Surface mission" and "the Bunker mission"
  (8, all the first missions'); the name alone before a dash (3, the
  first missions'); and "second Surface mission" and "second Bunker
  mission" (8), where the number comes before the name. The last 19
  were under both missions, in both directions: Surface 1's page had 11
  for its 7, Bunker 1's 12 for its 8, Surface 2's 13 for its 8 and
  Bunker 2's 13 for its 7. No other mission was affected: the other 131
  descriptions name one mission each, and the one mission's name used
  as a plain word (Depot's "train") was already passed over. This entry
  had said that thirteen descriptions carry a number and that 161 name
  exactly one mission; the second counted names, not missions.
- **The rule now** (the owner's choice of four, 2026-12-26).
  `portRaLevelsNamed` and `portRaWhereNamed`
  (`port/src/port_ra_levels.c`) take the description and the title. For
  "Surface" and "Bunker" the description's own number decides: I, II, 1
  or 2 after the name, or first, second, 1st or 2nd before it, a whole
  word. When the description gives the name alone, a number in the
  title decides the same way (the set's titles number the second
  missions: "Severnaya Bunker II"). When neither has one, it is the
  first of the two, which is how the set writes: it numbers the second
  mission and mostly leaves the first plain. A description that numbers
  a name once is not asked again for the same name given alone beside
  it. The title is read for nothing else: an achievement whose
  description names no mission is still under General, whatever its
  title says, and a difficulty is read from the description only.
- **What it changes.** Everything that goes by the reading: the
  folder's mission pages and the index's counts, the watch's list of
  the mission being played, a challenge's mark, cards and pop-ups (one
  of Bunker 1's that the set held under way in Bunker 2 would have
  shown there), and the badges a mission's load makes ready, up to 4
  to 6 fewer on each of the four missions. Nothing is earned
  differently: the set alone decides that.
- **Its limit.** With the real set's wording the description decides
  all 30 and the title none; the title is there for a description
  reworded to the name alone. An achievement of a second mission whose
  description and title both give the name alone would be under the
  first mission, and its challenge and its badge would not be shown in
  its own. Before, such a one was under both: the old rule was wrong by
  showing too much, and this one, were the set to write that way, by
  hiding.
- **Not chosen:** the title only as a second reading, with the name
  alone still both missions (it mends one direction: the first
  missions' achievements, plain in title and description, would stay
  on the second missions' pages); and a table of the 19 achievements'
  numbers, which would put the set's data in the repository and say
  nothing of an achievement added later.
- **Files:** `port/src/port_ra_levels.c`, `port/include/port_ra_levels.h`,
  and the callers, which now hand over the title: `port_ra_pages.c`,
  `port_ra_menu.c`, `port_ra_play.c`, `port_ra_badges.c`. No setting,
  no draw call and no load is added.
- **Validation.** `test_ra_play.sh` (the reading: a number after, an
  ordinal before, the name alone, the title's number, a title that
  names nothing by itself; its cases moved to
  `scripts/port/test_ra_levels.c`, since `test_ra_play.c` was at the
  length limit), `test_ra_menu.sh` (the groups: the name alone under
  the first mission, a numbered title or description under the second)
  and `test_ra_client.sh` pass at 32 and 64 bits in the container, and
  the changed harness sources pass a clang syntax check. Their
  sentences are made up in the set's forms; none is the set's.
  **Against the real set:** a scratch program, not committed, compiled
  `port_ra_levels.c` and read the titles and descriptions of a study
  build's report (one hidden run with the owner's login, spectator
  mode, the report deleted afterwards): Surface 1 has 7, Bunker 1 8,
  Surface 2 8 and Bunker 2 7, each of the 30 under the mission its
  title or wording says, none under two missions, and the other
  sixteen missions' counts as before (7 to 9 each). The 32-bit Windows
  game builds. The 64-bit gate over a headless tree and a video tree
  with the client (411 and 512 files, none failed), no narrowing, the
  unprototyped calls as allowed, `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects` pass. **Not seen in the
  game:** no run opened the list or showed a challenge, since no
  harness run starts the client; the owner's next look at the Bunker
  pages is the first. No late-load audit was run for the badges, for
  the same reason: a mission's load now makes ready only its own, and
  a badge not made ready is left out of a pop-up, never loaded in
  play.

**The gate's Linux video tree gets the client (2026-12-26).** Tooling
and bookkeeping; no game file changes. Until now none of the three
trees CI's tests job checks at 64 bits with GCC had the client, so
nothing held its files to `lp64_pointer_types.py check`, and `RaCall`
stood unjudged (the bullet "CI's gate trees stay without the client"
above).

- **The finding again.** In the goldeneye image at `472b2953`, with
  `-DGE_RETROACHIEVEMENTS=ON` added to CI's line for
  `build/lp64/gate-video`, the check over `gate` and `gate-video` named
  `RaCall` and no other type; over the trees as CI configured them it
  printed `OK: 121 pointer-only types`.
- **`RaCall` judged.** It is its own record. `raServerCall`
  (`port/src/port_ra_client.c`) allocates one by `sizeof(*call)`, which
  the scan does not count; the request pump
  (`port/src/port_http_async.cpp`) keeps its address as a whole
  `void *` and hands it back once; `raHttpDone` reads the two members
  (`callback` at 0, `data` at 4 or 8), calls through them and frees it.
  No other record is read through the type and no other code names it,
  so there is no 64-bit defect and nothing for the layout probe to
  pin. Its row is in FORK-089's R11 table
  ([the page](FORK-089/LP64-005-tasks-1-4.md)) and its line in
  `scripts/port/lp64_pointer_types.txt`, now 122 types.
- **CI.** `.github/workflows/windows-release.yml` configures
  `build/lp64/gate-video` with `-DGE_RETROACHIEVEMENTS=ON`: one switch
  on the existing line, no new tree. The gate, `narrowing --check`,
  `unprototyped --check` and the pointer-type check now read the
  client's and rcheevos' files with GCC on every push, and a later
  pointer-only type there fails the tests job until it is judged. The
  line had to change with the list: the check compares both ways, so
  over a video tree without the client it reports `no longer
  pointer-only: RaCall` (the list's comment and
  `scripts/port/native_64bit_rules.md` say so). `gate-mingw` stays
  without the client, for the `fabsf` reason above; the pointer-type
  check never read that tree, whose Windows-only types are judged by
  hand.
- **What it costs.** `gate-video` goes from 466 files to 512. CI's step
  as changed, over its three trees, in the goldeneye image on the
  owner's laptop: 51.7 s (gate), 52.3 s (narrowing), 41.4 s
  (unprototyped) and 103.5 s (pointer types), against 49.2, 48.9, 39.8
  and 102.3 s with the video tree as before, and 5.2 s against 4.7 to
  configure it: about 9 s in 240, under 4%. On the runner the step took
  2 min 55 s in run 52008314944, in a `tests (gate)` job of 3 min 54 s
  that ends long before the macOS job does, so about 7 s more is
  expected there. That figure is an estimate until a run has it.
- **Validation.** In the goldeneye image (GCC 13), the step as changed:
  411, 512 and 464 files compiled with none failed, `OK: 0 narrowings`,
  `OK: 3 unprototyped calls in 3 files, all allowed`, `OK: 122
  pointer-only types, as pinned`; `test_lp64_pointer_types.py` (16
  tests) passes there. A video tree with `GE_RA_TEST` and `GE_RA_STUDY`
  on as well also gives 122, so the test and study builds add no such
  type. Over the trees without the client the pointer-type check fails
  as described, naming `RaCall` alone. On the host, `lp64_casts.py
  check` and `lp64_overlays.py check --no-defects` pass; no C or C++
  file changed. **Not run:** the macOS and Apple TV trees are not read
  by this check, as before.

**Validation (CHALLENGE ENDED only for a loss in play, 2026-12-26):**
the rule under "CHALLENGE ENDED" above, after the owner's Runway run.

- **Why a load ends the challenge: the game's mission timer, not the
  memory map.** A study build's report (`ra_coverage.py`, kept local)
  lists what the Runway timed achievement's logic reads. Every address
  is a plain variable in the game's data and bss; none is a record of
  the console's level memory (the 0 answer) and none is the stack
  byte. One is `mission_timer` (the map's row at `0x80079A20`). The
  game sets it to 0 as a mission loads (`bondviewLoadSetupIntroSection`
  in `src/game/bondview_r.c`, which `src/game/lv.c` runs for every
  stage but the title screen) and adds to it only while the camera is
  the player's (`src/game/bondview2.c`: `CAMERAMODE_FP` with the timer
  active, and the two modes with no camera at all). So on the title
  screen and in the menus it still holds the last mission's time, a
  load makes it 0, it stays 0 through the overview and the swirl, and
  it counts from the tick the swirl ends. A hidden report run into
  Runway on Agent (`--stage 35`, 2,400 frames, the timer logged once a
  second by `GE_RA_STUDY_PEEK`) read 0 at each of its 23 readings in
  the load and the unskipped opening shot, logged `ge: ra: challenge
  began:` for the achievement straight after the game's `ge: intro:
  Bond swirl ended`, and read the timer counting from the next second
  on. That run starts in the mission with no mission before it, and
  the challenge was not under way before the swirl ended. The owner's
  log has the other half: two runs of Dam, then the challenge
  beginning in the menus with Runway and Agent chosen, ending in
  Runway's first frames and beginning again straight after `Bond swirl
  ended`. What the set compares the timer with was not read and is not
  recorded here. The timer's code is the original game's, so a console
  is expected to end and begin the challenge at the same moments; that
  was not compared. Nothing the map answers was changed.
- **The harness.** `test_ra_client.sh`'s `play` run
  (`scripts/port/test_ra_client_play.c`, where port_ra_play.c is held
  beside rcheevos; its stand-in for the game now has
  `portRaGamePlaying`, 1 unless a step says a mission is loading)
  starts its first mission in the opening shot with the challenge
  under way from the menus: CHALLENGE STARTED shows as before; the
  challenge ends, its mark goes and the log has the "(not said: ...)"
  line and no plain `challenge lost:`; 30 frames later play begins
  with the challenge under way again, its mark is back, and every
  waiting pop-up takes its turn without a CHALLENGE ENDED among them.
  The step after it loses the challenge in play and still gets its
  CHALLENGE ENDED, so the end before play used up nothing. In the
  third mission a Suspend Point is loaded while the stand-in says the
  opening shot is running: the end that follows is not said, and the
  loss after play begins is. With the rule switched off in
  `raChallengeEnded` the first of these fails at the "(not said" line.
  It passes at 32 and 64 bits in the goldeneye image, with
  `test_ra_play.sh` (unchanged: `port_ra_toast.c` is untouched).
- **The checks.** The worktree's own `bash .githooks/pre-commit`
  passes. The 64-bit gate in the goldeneye image (GCC 13) over
  `build/lp64/gate` and `build/lp64/gate-video`, the second with the
  client: 411 and 513 files compiled with none failed, `OK: 0
  narrowings`, `OK: 3 unprototyped calls in 3 files, all allowed` and
  `OK: 122 pointer-only types, as pinned`. Run again on 2026-12-27
  with the change on top of the Mission Status Mark (FORK-147): 412
  and 516 files, none failed, and the same three lines; the harness
  passes there at both widths too. On the host
  `lp64_casts.py check` (24 casts, all allowed) and
  `lp64_overlays.py check --no-defects` (1,670 sites, all reviewed)
  pass. `gate-mingw`, which has no client, was not built. The 32-bit
  Windows game builds with `worktree_build.py`, as the releases are
  and as a study build.
- **Triangles and draw calls:** unchanged. The rule removes a pop-up;
  nothing new is drawn, loaded or read from a file, and the tick reads
  one more variable of the game. No benchmark or late-load audit.
- **The owner's play (2026-12-27):** with the build installed
  (`bb412796`, the change on top of FORK-147) the owner played Runway
  on Agent and reported that it works: no CHALLENGE ENDED as the
  mission began.
- **Not verified:** whether the owner also let a timed challenge run
  out in play to see CHALLENGE ENDED once was not reported; the harness
  holds that. A Suspend Point really taken in an opening shot was not
  tried; the harness holds that rule with a stand-in.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 9) `port_ra_site.c`
includes `<SDL3/SDL.h>` and tests `SDL_OpenURL` for true. The page was not
opened in a run. The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-002's driven play) a build
with `-DGE_RETROACHIEVEMENTS=ON` failed to compile rcheevos: upstream 1.1.0
gives every C file an `-include` of its own, and CMake dropped the repeated
option from `ge_rcheevos`, leaving the prefix header on the line as a second
source file. The option is now given as one `SHELL:` item (`CMakeLists.txt`).
The console's `ra` command also used a compare that upstream renamed
(`portStrEqI`, `port/src/port_console.c`). With both, a 32-bit Windows tree
with the client compiles and links with no warning. Its game was not
started: the branch's ordinary tree and the play build have no client.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31)
upstream's settings LTK Difficulties, Cheat Hints and Skip Intro do not
pause achievements (owner decision, with UPS-007's plan):
`ra_fairplay_reviewed.txt` has their lines. The account page types through
upstream's on-screen keyboard, which has this entry's additions: the long
fields, lower case, the masked password and the fifth button.

The same stage found that the Options folder had had no Achievements row on
that branch since UPS-002, nor the login's keyboard. `CMakeLists.txt` gave
`GE_RETROACHIEVEMENTS` to a list of files, and the parts of `front.c` and
`input_pc.c` that upstream had split off were not on it, so the pages were
compiled out without a word. The actions' tables in `port_joyport.h` also had
one entry fewer in some files than in others. The whole game gets the switch
now. Checked: every page of the folder pictured beside `main`'s build, with
the same rows; Achievements and its list opened and left by a made-up
DualSense, and the account page by the harness's word for it. No login was
made.

On the `upstream-1.1.0` branch (FORK-148, UPS-008, 2026-12-31) two of
upstream's settings pause achievements (owner decision, with UPS-008's
plan): Train Patch (`fix_xenia_time`), which gives the longer bomb timer on
Train, and Cutscene Actions (`cutscene_actions`), with which guards can be
shot and doors opened while a mission opens. Each holds for the mission it
was on in, as Allow Noclip does, since what it gave is kept, and has Allow
Noclip's notice. None of upstream's other Tweaks and Fixes pauses; its
Shoot-Through Fix stops a fault on both sides. `test_ra_hold.c` covers the
order, the notices and the hold, and `ra_stub_server.py` has a run for each.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) achievements
pause in Co-Op (accepted with UPS-009's plan). A Co-Op mission is a
multiplayer game to the console's memory, which no achievement set describes,
and teammates make a mission easier. The reason is `PORT_RA_FAIR_COOP`, with
the notice "Co-Op mission" / "Play a mission alone to earn achievements."; it
lasts as long as the Co-Op mission does. `test_ra_hold.c` covers it.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) the
multiplayer setup's Cheats page does not pause achievements (decision 3 of
UPS-010's plan). Its switches act only in a game of two or more players and
are never saved, so none can reach a solo mission, and Co-Op, which plays
the missions, is paused already.
