# rcheevos 12.5.0

Unmodified files from <https://github.com/RetroAchievements/rcheevos>, tag
`v12.5.0` (commit `1433173220a7eaede6a9ed7a18e94117be1821e0`, its `master`
branch), MIT (`LICENSE`). It is the RetroAchievements client library: it
evaluates a set's logic and builds and reads the server's requests. Used only
by builds configured with `-DGE_RETROACHIEVEMENTS=ON` (FORK-136,
[the plan](../../../scripts/port/retro_achievements_plan.md)).

- Source archive: `https://api.github.com/repos/RetroAchievements/rcheevos/tarball/v12.5.0`,
  sha256 `ce1cdd2770c12a2b337b000e1f99bb7e133f08ceaf8e3f3a7bc9a70481b7f652`
  as downloaded on 2026-12-20.
- From its root: `LICENSE`, and the whole of `include/` and `src/`. Its
  `test/` and `validator/` folders, `README.md`, `CHANGELOG.md` and
  `Package.swift` are left out.
- The game compiles a subset, listed in `CMakeLists.txt` (`RCHEEVOS_SRC`):
  the client, the API and runtime code, and ROM hashing. Disc, zip and
  encrypted hashing (`RC_HASH_NO_DISC`, `RC_HASH_NO_ZIP`,
  `RC_HASH_NO_ENCRYPTED`), RAIntegration, the external client and the
  libretro helpers are not compiled.
- Each file is compiled with `port/src/port_ra_rcheevos_prefix.h` read ahead
  of it (`-include`). That header keeps the game's own `isalpha`, `isdigit`
  and `isspace` and MinGW's `clock_gettime` out of these files; nothing in
  this folder is changed for it.

To update, replace `include/`, `src/` and `LICENSE` from one release and
change the version here, in `tools/THIRD_PARTY_NOTICES.txt` and in
`.bright-builds-rules-checks.tsv`. Do not edit the files in place.
