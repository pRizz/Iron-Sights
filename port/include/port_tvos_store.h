#ifndef PORT_TVOS_STORE_H
#define PORT_TVOS_STORE_H

/* The tvOS store (TV-003 Task 3, port/src/port_tvos_store.m). A tvOS app
 * may write only Library/Caches, which the system may empty, so the files a
 * player must not lose are mirrored into the app's defaults, one value each
 * under the key "store/<path relative to the root>": midas.ini,
 * gamecontrolleruser.txt, Data/Saves/<file>, Data/Devices/<x>.gedevice,
 * Data/Profiles/<x>.geprofile and .gestats, Data/MatchSettings/<x>.gemp,
 * Data/WeaponSets/<x>.gewset and Data/RetroAchievements/login.ini (RA-TV,
 * FORK-136: written back with mode 600 in a folder of mode 700; the badge
 * pictures beside it are not stored). Each value is the file compressed with LZFSE;
 * the values together stay under STORE_LIMIT (400 KB), below the 512 KB at
 * which tvOS warns (it ends the app at 1 MB; NSUserDefaults.h). The records
 * (missionstats.ini, reinforcementrecords.ini, headshots.ini,
 * whats_new_seen.txt in Data/Saves) always leave RECORDS_RESERVE (128 KB) of
 * it to the rest. A file that would pass its limit is not stored, its
 * earlier copy is kept, and "ge: store: full" is logged
 * (scripts/port/apple_tv_storage_research.md has the reasons). */

/* Writes each stored file missing under root (ending in '/'), and stores each
 * file of the set under root whose stored copy is missing or differs: the
 * copy on disk wins. Logs "ge: store: restored N, pushed M, K bytes". */
void portTvosStoreRestore(const char *root);

/* Scans the root every 2 s on a background queue (portTvosStoreScanOnce) and
 * registers portTvosStoreFlush with atexit. Call after portTvosStoreRestore. */
void portTvosStoreStart(const char *root);

/* One scan: stores a file that two scans in a row saw with the same size
 * and time and that differs from its stored copy, and removes the stored copy
 * of a file two scans in a row found missing. When the restore's marker is
 * gone from root, tvOS emptied it under the running game: the stored files are
 * written back and nothing is removed (this and the flush). */
void portTvosStoreScanOnce(void);

/* Stores every changed file and mirrors every removal now, without waiting
 * for two scans; from any thread (the scene leaving the foreground, exit,
 * and the game's own thread when a login is saved or forgotten). */
void portTvosStoreFlush(void);

/* Removes a private file (the achievements login) from the root and from
 * the store now, whatever the store's books say of it, so that neither a
 * scan nor the next start can write it back: a logout is not a removal to
 * mirror in time, and a copy the full store never took is in no book.
 * Nothing for any other file, or before the store has started. */
void portTvosStoreForget(const char *relative);

/* For a check (TV-004 Task 5): with GE_TVOS_PURGE=resume, removes the
 * stored files and the restore's marker from the root, as tvOS emptying
 * Library/Caches while the app was away would, so the next scan restores
 * them; otherwise nothing. The scene calls it on returning to the foreground.
 * GE_TVOS_PURGE=start does the same in portTvosStoreRestore, before it
 * restores. */
void portTvosStoreForeground(void);

/* 1 once tvOS has posted NSUserDefaultsSizeLimitExceededNotification (the
 * defaults passed 512 KB), which the store also logs as "ge: store: the
 * system warned at its limit"; else 0. */
int portTvosStoreLimitWarned(void);

/* Uses the defaults suite NAME instead of the app's standard defaults; for
 * the test (scripts/port/test_tvos_store.m). NULL goes back to the standard. */
void portTvosStoreUseSuite(const char *name);

#endif
