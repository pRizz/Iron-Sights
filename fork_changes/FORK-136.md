# FORK-136 — RetroAchievements: client, memory map and play behind a build switch (off in releases)

**Status:** in progress, and in no release. The owner accepted
[the plan](../scripts/port/retro_achievements_plan.md) on 2026-12-20, after
a player asked for RetroAchievements in
[issue 19](https://github.com/pRizz/Iron-Sights/issues/19). RA-000 (the
plan) and RA-001 (the client skeleton) are done, RA-002 (the memory
study) has reached its gate, the map answering all 141 of the real set's
achievements, and RA-003 (play: the fair-play pause, Suspend Points,
pop-ups, the sound and rich presence) is built and checked by harness
and stand-in server, with the owner's play-test of a few achievements
still to come. The code is built only with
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
  fixed `g_Props` slot and 10 a guard slot by its index, which hold the
  same thing as on the console only while the fork's settings spawn
  nothing extra, and no achievement has been earned in play yet.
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
  over it), Enemy Boxes, Enemy X-Ray, Explosive Rounds, Ludicrous Sprint.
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
    with its menu name; nothing checks that yet.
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
  - A setting can be turned off and play goes on. A debug switch holds
    for the whole run, so with one the client is put in spectator mode
    before the set is asked for; rcheevos then keeps the mode for the
    game, starts no session and sends no ping.
  - The fair-play look is five setting reads and one test a tick, and the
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
  under the Suspend Points notice's row, 190 units wide or the view's
  width less 16, drawn where `portStateRender` is and so over every
  screen:
  - one **pop-up** at a time from a queue of 8, each for its kind's time
    with a 0.2 s fade in and 0.4 s out: ACHIEVEMENT UNLOCKED (title,
    "N points - description", 5 s), RETROACHIEVEMENTS (the game and
    "name: N of M earned[, K not supported]" as the set loads, 5 s; a
    red one for a failed login, a refused request, a lost connection or
    the server's own notice, 6 s), GAME COMPLETED (8 s), ACHIEVEMENTS
    PAUSED (the reason and "Turn it off to earn achievements." or, for a
    switch, "Start the game without it to earn achievements.", 6 s;
    said again as each mission starts while the pause lasts),
    ACHIEVEMENTS ACTIVE (3 s), and NOT AWARDED (a study run, which can
    send nothing). The same pop-up is not queued twice; a full queue
    gives up its oldest waiting pop-up that is not an unlock or
    completion, and drops the new one only when all that wait are.
  - the **progress line**, "12/20  title", for the one achievement
    rcheevos reports progress for, until rcheevos hides it;
  - the **challenges**, up to four titles under CHALLENGE, each until its
    challenge ends. Both are cleared when the set's progress is reset or
    replaced, and rcheevos says afresh what is under way.
  - Text is the set's, as printable ASCII (`portRaToastAscii`:
    typographic quotes, dashes and the ellipsis written plainly, any
    other character as `?`), cut to the panel's width by `portHudLabel`.
    There are no badges: RA-004 fetches them.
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
    rectangles (`portHudPanel`) and two or three lines of text
    (`portHudLabel`, the game's text path: a textured rectangle a
    character); the progress line two rectangles and one line; the
    challenges two rectangles and up to five lines. A pop-up with its
    three lines full is about 110 characters, so about 224 triangles;
    at FORK-111's 155 ns a triangle that is about 35 microseconds a
    frame for the seconds it shows, and the most all three can come to
    together, about 330 characters, is near 0.1 ms. No setting turns
    them off yet (RA-004's page has the pop-up and sound rows); logging
    out, or a build without the switch, draws none.
  - **Input:** a pop-up is a notice. It takes no input, holds none and
    stops nothing, on any of the four inputs.
- **The sound** is one of the ROM's, the lift's bell
  (`TRAIN_SLIDE_DOOR_SLIDE_SFX`, through `sndPlaySfx` as the lifts ring
  it), for an unlock and for completion. It rings as the pop-up comes up
  and not as the achievement is earned (`portRaPlayView`,
  `portRaToastRings`): a mission's end can earn several in one frame,
  and a capture of two earned together had both bells in one moment, so
  each rings with its own pop-up, 5 s apart, and one that waits behind
  another notice rings when its turn comes. A notice has no sound.
  Measured, not heard: in a capture of the stand-in run
  (`GE_AUDIO_CAPTURE`), compared sample for sample with a paused run's,
  whose mix is the same until the bell, one bell is about 1.2 s long
  with its loudest tenth of a second at an RMS of 1,780 of 32,768, under
  the boot music's 4,500 beside it; the two together had been 3,570.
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

**Hooks in files other work shares:** `src/boss.c` (four lines after
`lvlTick()`, and six beside `portStateRender` for the pop-ups, under
`GE_RETROACHIEVEMENTS`), `port/src/port_state.c` (the set's progress
beside a Suspend Point: six lines in `stateWrite` and eight in
`stateApply`, under the same), `port/src/romdata.c` (four lines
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
`port_ra_memory.c`, `port_ra_memmap_us.c`, `port_ra_report.c`,
`port_ra_study.c`, `port_ra_fairplay.c`, `port_ra_toast.c`,
`port_ra_play.c`, `port_ra_game.c`,
`port_ra_rcheevos_prefix.h`, `port_http_async.cpp`;
`port/include/port_ra.h`, `port_ra_core.h`, `port_ra_memory.h`,
`port_ra_report.h`, `port_ra_fairplay.h`, `port_ra_toast.h`,
`port_ra_play.h`, `port_ra_game.h`, `port_http_async.h`;
`port/third_party/rcheevos`;
`scripts/port/test_ra_client.{sh,c,h}`, `test_ra_client_play.c`,
`test_ra_play.{sh,c}`, `test_ra_memory.{sh,c}`,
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
