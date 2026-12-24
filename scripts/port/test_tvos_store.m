/* The tvOS store (TV-003 Task 3, scripts/port/apple_tv_tv_003.md):
 * port/src/port_tvos_store.m, compiled for macOS against Foundation, keeps
 * the files a player must not lose in a defaults suite, since tvOS may empty
 * the app's Library/Caches. Each case uses its own root folder and its own
 * suite, removed at the end. Run by scripts/port/test_tvos_store.sh. */
#import <Foundation/Foundation.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_ra.h"
#include "port_tvos_store.h"

static char sLog[8192];

/* The game's console (port_console.c); here it keeps the lines for the cases. */
void portConLogf(const char *fmt, ...)
{
    va_list args;
    size_t used = strlen(sLog);

    va_start(args, fmt);
    vsnprintf(sLog + used, sizeof(sLog) - used, fmt, args);
    va_end(args);
}

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_tvos_store: FAILED %s:%d: %s\nlog:\n%s", __FILE__, __LINE__, #cond, sLog); \
            exit(1); \
        } \
    } while (0)

static NSString *sRoot;
static NSString *sSuite;

static NSUserDefaults *suite(void)
{
    return [[NSUserDefaults alloc] initWithSuiteName:sSuite];
}

static void begin(const char *name)
{
    char folder[] = "/tmp/midas-tvos-store.XXXXXX";

    CHECK(mkdtemp(folder) != NULL);
    sRoot = [NSString stringWithFormat:@"%s/", folder];
    sSuite = [NSString stringWithFormat:@"midas.test-tvos-store.%d.%s", getpid(), name];
    [suite() removePersistentDomainForName:sSuite];
    sLog[0] = '\0';
    portTvosStoreUseSuite(sSuite.UTF8String);
}

static void end(void)
{
    [suite() removePersistentDomainForName:sSuite];
    [[NSFileManager defaultManager] removeItemAtPath:sRoot error:nil];
}

static NSString *path(NSString *relative)
{
    return [sRoot stringByAppendingString:relative];
}

static void writeData(NSString *relative, NSData *data)
{
    NSString *full = path(relative);

    [[NSFileManager defaultManager] createDirectoryAtPath:full.stringByDeletingLastPathComponent
                              withIntermediateDirectories:YES attributes:nil error:nil];
    CHECK([data writeToFile:full atomically:NO]);
}

static void writeFile(NSString *relative, NSString *text)
{
    writeData(relative, [text dataUsingEncoding:NSUTF8StringEncoding]);
}

/* KB bytes that do not compress, so their stored size is known. */
static NSData *noise(NSUInteger kb)
{
    NSMutableData *data = [NSMutableData dataWithLength:kb * 1024];

    arc4random_buf(data.mutableBytes, data.length);
    return data;
}

static NSString *readFile(NSString *relative)
{
    NSData *data = [NSData dataWithContentsOfFile:path(relative)];

    return data == nil ? nil : [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
}

/* The store keeps each file LZFSE-compressed. */
static void store(NSString *relative, NSString *text)
{
    NSData *data = [[text dataUsingEncoding:NSUTF8StringEncoding]
        compressedDataUsingAlgorithm:NSDataCompressionAlgorithmLZFSE error:nil];

    [suite() setObject:data forKey:[@"store/" stringByAppendingString:relative]];
}

static NSData *storedData(NSString *relative)
{
    NSData *data = [suite() dataForKey:[@"store/" stringByAppendingString:relative]];

    return [data decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmLZFSE error:nil];
}

static NSString *stored(NSString *relative)
{
    NSData *data = storedData(relative);

    return data == nil ? nil : [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
}

static void restore_writes_missing_files(void)
{
    // Arrange
    begin("restore");
    store(@"Data/Saves/eeprom.bin", @"saved game");
    store(@"midas.ini", @"[video]");

    // Act
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([readFile(@"midas.ini") isEqualToString:@"[video]"]);
    CHECK(strstr(sLog, "ge: store: restored 2, pushed 0") != NULL);
    end();
}

static void disk_copy_wins_at_start(void)
{
    // Arrange
    begin("disk");
    store(@"midas.ini", @"old");
    writeFile(@"midas.ini", @"new");

    // Act
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert
    CHECK([readFile(@"midas.ini") isEqualToString:@"new"]);
    CHECK([stored(@"midas.ini") isEqualToString:@"new"]);
    end();
}

static void new_file_on_disk_is_pushed(void)
{
    // Arrange
    begin("new");
    portTvosStoreRestore(sRoot.UTF8String);
    writeFile(@"Data/Profiles/Bond.geprofile", @"profile");

    // Act
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();

    // Assert
    CHECK([stored(@"Data/Profiles/Bond.geprofile") isEqualToString:@"profile"]);
    end();
}

static void removal_is_mirrored(void)
{
    // Arrange
    begin("removal");
    writeFile(@"Data/WeaponSets/Golden.gewset", @"set");
    portTvosStoreRestore(sRoot.UTF8String);
    CHECK(stored(@"Data/WeaponSets/Golden.gewset") != nil);
    [[NSFileManager defaultManager] removeItemAtPath:path(@"Data/WeaponSets/Golden.gewset") error:nil];

    // Act
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();

    // Assert
    CHECK(stored(@"Data/WeaponSets/Golden.gewset") == nil);
    end();
}

static void purge_while_running_restores(void)
{
    // Arrange: tvOS empties Library/Caches while the game runs
    begin("purge-scan");
    writeFile(@"Data/Saves/eeprom.bin", @"saved game");
    writeFile(@"midas.ini", @"[video]");
    portTvosStoreRestore(sRoot.UTF8String);
    for (NSString *name in [[NSFileManager defaultManager] contentsOfDirectoryAtPath:sRoot error:nil])
    {
        CHECK([[NSFileManager defaultManager] removeItemAtPath:path(name) error:nil]);
    }

    // Act
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();

    // Assert: the copies stay, and the files are back
    CHECK([stored(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([readFile(@"midas.ini") isEqualToString:@"[video]"]);
    CHECK(strstr(sLog, "ge: store: the root was emptied") != NULL);
    end();
}

static void purge_before_flush_keeps_copies(void)
{
    // Arrange
    begin("purge-flush");
    writeFile(@"Data/Profiles/Bond.geprofile", @"profile");
    portTvosStoreRestore(sRoot.UTF8String);
    for (NSString *name in [[NSFileManager defaultManager] contentsOfDirectoryAtPath:sRoot error:nil])
    {
        CHECK([[NSFileManager defaultManager] removeItemAtPath:path(name) error:nil]);
    }

    // Act
    portTvosStoreFlush();

    // Assert
    CHECK([stored(@"Data/Profiles/Bond.geprofile") isEqualToString:@"profile"]);
    CHECK([readFile(@"Data/Profiles/Bond.geprofile") isEqualToString:@"profile"]);
    end();
}

static void files_outside_the_set_are_ignored(void)
{
    // Arrange
    begin("outside");
    writeFile(@"Data/Logs/ge_direct.log", @"log");
    writeFile(@"Data/shaders_base.txt", @"shaders");
    writeFile(@"Data/Profiles/notes.txt", @"notes");
    writeFile(@"gamecontrollerdb.txt", @"db");

    // Act
    portTvosStoreRestore(sRoot.UTF8String);
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();

    // Assert
    CHECK(stored(@"Data/Logs/ge_direct.log") == nil);
    CHECK(stored(@"Data/shaders_base.txt") == nil);
    CHECK(stored(@"Data/Profiles/notes.txt") == nil);
    CHECK(stored(@"gamecontrollerdb.txt") == nil);
    end();
}

static void unstable_file_waits(void)
{
    // Arrange
    begin("unstable");
    portTvosStoreRestore(sRoot.UTF8String);
    writeFile(@"Data/MatchSettings/Mine.gemp", @"one");
    portTvosStoreScanOnce();
    writeFile(@"Data/MatchSettings/Mine.gemp", @"one two");

    // Act
    portTvosStoreScanOnce();
    NSString *afterChange = stored(@"Data/MatchSettings/Mine.gemp");
    portTvosStoreScanOnce();

    // Assert
    CHECK(afterChange == nil);
    CHECK([stored(@"Data/MatchSettings/Mine.gemp") isEqualToString:@"one two"]);
    end();
}

static void flush_pushes_unscanned_change(void)
{
    // Arrange
    begin("flush");
    portTvosStoreRestore(sRoot.UTF8String);
    writeFile(@"gamecontrolleruser.txt", @"mapping");
    writeFile(@"Data/Devices/pad.gedevice", @"device");

    // Act
    portTvosStoreFlush();

    // Assert
    CHECK([stored(@"gamecontrolleruser.txt") isEqualToString:@"mapping"]);
    CHECK([stored(@"Data/Devices/pad.gedevice") isEqualToString:@"device"]);
    end();
}

static void values_are_compressed(void)
{
    // Arrange
    begin("compressed");
    NSString *text = [@"" stringByPaddingToLength:100 * 1024 withString:@"f1_m00_d0_best=0,0,0\n" startingAtIndex:0];
    writeFile(@"midas.ini", text);

    // Act
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert
    CHECK([stored(@"midas.ini") isEqualToString:text]);
    CHECK([suite() dataForKey:@"store/midas.ini"].length < 10 * 1024);
    end();
}

static void limit_keeps_earlier_copies(void)
{
    // Arrange
    begin("limit");
    NSData *save = noise(300);
    writeData(@"Data/Saves/eeprom.bin", save);
    portTvosStoreRestore(sRoot.UTF8String);
    writeFile(@"Data/Profiles/Bond.geprofile", @"first");
    portTvosStoreFlush();
    writeData(@"Data/Profiles/Bond.geprofile", noise(150));

    // Act
    portTvosStoreFlush();

    // Assert
    CHECK([stored(@"Data/Profiles/Bond.geprofile") isEqualToString:@"first"]);
    CHECK([storedData(@"Data/Saves/eeprom.bin") isEqualToData:save]);
    CHECK(strstr(sLog, "ge: store: full") != NULL);
    end();
}

static void records_leave_room_for_saves(void)
{
    // Arrange
    begin("records");
    writeData(@"Data/Saves/reinforcementrecords.ini", noise(250));
    portTvosStoreRestore(sRoot.UTF8String);
    writeData(@"Data/Profiles/Bond.geprofile", noise(100));
    writeData(@"Data/Saves/missionstats.ini", noise(10));

    // Act
    portTvosStoreFlush();

    // Assert: the profile takes the room the records leave; the next record does not
    CHECK(storedData(@"Data/Saves/reinforcementrecords.ini") != nil);
    CHECK(storedData(@"Data/Profiles/Bond.geprofile") != nil);
    CHECK(storedData(@"Data/Saves/missionstats.ini") == nil);
    CHECK(strstr(sLog, "ge: store: full: Data/Saves/missionstats.ini") != NULL);
    end();
}

static void limit_notification_is_logged(void)
{
    // Arrange
    begin("limit-note");
    portTvosStoreRestore(sRoot.UTF8String);

    // Act: tvOS posts this when the defaults pass 512 KB (the constant is not on macOS)
    [[NSNotificationCenter defaultCenter] postNotificationName:@"NSUserDefaultsSizeLimitExceededNotification"
                                                        object:nil];

    // Assert
    CHECK(portTvosStoreLimitWarned());
    CHECK(strstr(sLog, "ge: store: the system warned at its limit") != NULL);
    end();
}

static void purge_on_resume_restores(void)
{
    // Arrange: a check that empties the root when the game comes back to the foreground
    begin("purge-resume");
    writeFile(@"Data/Saves/eeprom.bin", @"saved game");
    writeFile(@"midas.ini", @"[video]");
    setenv("GE_TVOS_PURGE", "resume", 1);
    portTvosStoreRestore(sRoot.UTF8String);
    CHECK([readFile(@"midas.ini") isEqualToString:@"[video]"]);

    // Act
    portTvosStoreForeground();
    BOOL emptied = readFile(@"midas.ini") == nil && readFile(@"Data/Saves/eeprom.bin") == nil;
    portTvosStoreScanOnce();
    unsetenv("GE_TVOS_PURGE");

    // Assert
    CHECK(emptied);
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([readFile(@"midas.ini") isEqualToString:@"[video]"]);
    CHECK(strstr(sLog, "ge: store: the root was emptied; restored 2 files") != NULL);
    end();
}

static void purge_at_start_restores(void)
{
    // Arrange: a stored save, and a copy on disk that the purge takes
    begin("purge-start");
    store(@"Data/Saves/eeprom.bin", @"stored game");
    writeFile(@"Data/Saves/eeprom.bin", @"disk game");
    setenv("GE_TVOS_PURGE", "start", 1);

    // Act
    portTvosStoreRestore(sRoot.UTF8String);
    unsetenv("GE_TVOS_PURGE");

    // Assert: the disk copy went before the restore, so the stored one is back
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"stored game"]);
    CHECK(strstr(sLog, "ge: store: restored 1, pushed 0") != NULL);
    end();
}

static void foreground_without_purge_keeps_files(void)
{
    // Arrange
    begin("no-purge");
    writeFile(@"midas.ini", @"[video]");
    portTvosStoreRestore(sRoot.UTF8String);

    // Act
    portTvosStoreForeground();

    // Assert
    CHECK([readFile(@"midas.ini") isEqualToString:@"[video]"]);
    end();
}

/* RA-TV (FORK-136): the RetroAchievements login file. */
#define LOGIN @"Data/RetroAchievements/login.ini"

/* port_ra_login.c's root, as port_macos_data.c gives an Apple TV build's. */
const char *portRootPath(const char *name)
{
    static char full[4][1024];
    static int next;
    char *out = full[next++ & 3];

    snprintf(out, sizeof(full[0]), "%s%s", sRoot.UTF8String, name);
    return out;
}

static int mode(NSString *relative)
{
    struct stat info;

    return stat(path(relative).fileSystemRepresentation, &info) == 0 ? (int) (info.st_mode & 0777) : -1;
}

static PortRaLogin aLogin(void)
{
    PortRaLogin login;

    memset(&login, 0, sizeof(login));
    snprintf(login.username, sizeof(login.username), "tester");
    snprintf(login.token, sizeof(login.token), "notARealToken0123");
    return login;
}

static void emptyTheRoot(void)
{
    for (NSString *name in [[NSFileManager defaultManager] contentsOfDirectoryAtPath:sRoot error:nil])
    {
        CHECK([[NSFileManager defaultManager] removeItemAtPath:path(name) error:nil]);
    }
}

static void login_is_restored_private(void)
{
    // Arrange: a stored login and an empty root, as after a purge
    begin("login-restore");
    store(LOGIN, @"login");

    // Act
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert: the file is the player's alone, as port_ra_login.c writes it
    CHECK([readFile(LOGIN) isEqualToString:@"login"]);
    CHECK(mode(LOGIN) == 0600);
    CHECK(mode(@"Data/RetroAchievements") == 0700);
    end();
}

static void a_saved_login_is_stored_at_once(void)
{
    // Arrange
    begin("login-save");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();

    // Act: no scan follows; a game ended now must still have it
    CHECK(portRaLoginSave(&login) == 1);

    // Assert
    CHECK(stored(LOGIN) != nil);
    CHECK([stored(LOGIN) isEqualToString:readFile(LOGIN)]);
    end();
}

static void a_logout_leaves_nothing_to_restore(void)
{
    // Arrange
    begin("login-forget");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();
    CHECK(portRaLoginSave(&login) == 1);

    // Act: a logout, and the game started again with no scan between
    portRaLoginForget();
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert
    CHECK(stored(LOGIN) == nil);
    CHECK(readFile(LOGIN) == nil);
    CHECK(portRaLoginLoad(&login) == 0);
    end();
}

static void a_logout_just_after_a_purge_is_not_undone(void)
{
    // Arrange: tvOS empties the root, and the player logs out before a scan
    begin("login-forget-purge");
    writeFile(@"Data/Saves/eeprom.bin", @"saved game");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();
    CHECK(portRaLoginSave(&login) == 1);
    emptyTheRoot();

    // Act
    portRaLoginForget();

    // Assert: the save is back; the login is in neither place
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK(readFile(LOGIN) == nil);
    CHECK(stored(LOGIN) == nil);
    end();
}

static void a_purge_brings_the_login_back(void)
{
    // Arrange: a purge is not a logout
    begin("login-purge");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();
    PortRaLogin back;
    CHECK(portRaLoginSave(&login) == 1);
    emptyTheRoot();

    // Act
    portTvosStoreScanOnce();

    // Assert
    CHECK(portRaLoginLoad(&back) == 1);
    CHECK(strcmp(back.username, "tester") == 0 && strcmp(back.token, "notARealToken0123") == 0);
    CHECK(mode(LOGIN) == 0600);
    end();
}

static void a_badge_is_not_stored(void)
{
    // Arrange: 161 of them are 1 MB; the game fetches them again
    begin("login-badge");
    writeData(@"Data/RetroAchievements/Badges/1.png", noise(4));
    portTvosStoreRestore(sRoot.UTF8String);

    // Act
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();
    portTvosStoreFlush();

    // Assert
    CHECK(storedData(@"Data/RetroAchievements/Badges/1.png") == nil);
    CHECK([suite() dictionaryRepresentation][@"store/Data/RetroAchievements/Badges/1.png"] == nil);
    end();
}

static void a_full_store_refuses_the_login_and_says_so(void)
{
    // Arrange: a save that leaves under 12 KB of the 400
    begin("login-full");
    NSData *save = noise(390);
    writeData(@"Data/Saves/eeprom.bin", save);
    portTvosStoreRestore(sRoot.UTF8String);
    CHECK([storedData(@"Data/Saves/eeprom.bin") isEqualToData:save]);

    // Act
    writeData(LOGIN, noise(12));
    portTvosStoreFlush();

    // Assert: said once, nothing pushed out for it, and the file still there
    CHECK(storedData(LOGIN) == nil);
    CHECK([storedData(@"Data/Saves/eeprom.bin") isEqualToData:save]);
    CHECK(strstr(sLog, "ge: store: full: Data/RetroAchievements/login.ini") != NULL);
    CHECK([NSData dataWithContentsOfFile:path(LOGIN)].length == 12 * 1024);
    end();
}

int main(void)
{
    @autoreleasepool
    {
        restore_writes_missing_files();
        disk_copy_wins_at_start();
        new_file_on_disk_is_pushed();
        removal_is_mirrored();
        purge_while_running_restores();
        purge_before_flush_keeps_copies();
        files_outside_the_set_are_ignored();
        unstable_file_waits();
        flush_pushes_unscanned_change();
        values_are_compressed();
        limit_keeps_earlier_copies();
        records_leave_room_for_saves();
        limit_notification_is_logged();
        purge_on_resume_restores();
        purge_at_start_restores();
        foreground_without_purge_keeps_files();
        login_is_restored_private();
        a_saved_login_is_stored_at_once();
        a_logout_leaves_nothing_to_restore();
        a_logout_just_after_a_purge_is_not_undone();
        a_purge_brings_the_login_back();
        a_badge_is_not_stored();
        a_full_store_refuses_the_login_and_says_so();
    }
    puts("test_tvos_store: PASS");
    return 0;
}
