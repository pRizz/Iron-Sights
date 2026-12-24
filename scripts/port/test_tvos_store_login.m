/* The tvOS store and the RetroAchievements login (RA-TV, FORK-136): the
 * login file is the store's one private file, restored readable by the
 * player alone, stored as soon as it is saved and forgotten as soon as the
 * player logs out. port/src/port_ra_login.c is compiled in as an Apple TV
 * build compiles it. Run by test_tvos_store.m's main. */
#include <string.h>
#include <sys/stat.h>

#include "port_ra.h"
#include "port_tvos_store.h"
#include "test_tvos_store.h"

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

static void a_logout_after_a_start_with_a_stored_login(void)
{
    // Arrange: the login was saved in an earlier run of the game
    begin("login-forget-later");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();
    CHECK(portRaLoginSave(&login) == 1);
    portTvosStoreRestore(sRoot.UTF8String);

    // Act
    portRaLoginForget();
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert
    CHECK(stored(LOGIN) == nil);
    CHECK(portRaLoginLoad(&login) == 0);
    end();
}

static void a_logout_forgets_a_login_the_full_store_refused(void)
{
    // Arrange: an older login is stored, and the store is too full to take the one on disk
    begin("login-forget-refused");
    NSData *save = noise(390);
    writeData(@"Data/Saves/eeprom.bin", save);
    [suite() setObject:[save compressedDataUsingAlgorithm:NSDataCompressionAlgorithmLZFSE error:nil]
                forKey:@"store/Data/Saves/eeprom.bin"];
    store(LOGIN, @"an older login");
    writeData(LOGIN, noise(12));
    portTvosStoreRestore(sRoot.UTF8String);
    CHECK([stored(LOGIN) isEqualToString:@"an older login"]);

    // Act: a logout, and the game started again
    portRaLoginForget();
    portTvosStoreRestore(sRoot.UTF8String);

    // Assert: the older login does not come back, and the save is untouched
    CHECK(stored(LOGIN) == nil);
    CHECK(readFile(LOGIN) == nil);
    CHECK(mode(LOGIN) == -1);
    CHECK([storedData(@"Data/Saves/eeprom.bin") isEqualToData:save]);
    end();
}

static void forgetting_removes_a_login_a_purge_recovery_put_back(void)
{
    // Arrange: a purge, and a scan that wrote the login back, between a logout's removal and here
    begin("login-forget-recovered");
    writeFile(@"Data/Saves/eeprom.bin", @"saved game");
    portTvosStoreRestore(sRoot.UTF8String);
    PortRaLogin login = aLogin();
    CHECK(portRaLoginSave(&login) == 1);
    emptyTheRoot();
    portTvosStoreScanOnce();
    CHECK(mode(LOGIN) == 0600);

    // Act
    portTvosStoreForget("Data/RetroAchievements/login.ini");
    portTvosStoreScanOnce();
    portTvosStoreScanOnce();

    // Assert: neither copy is left for a scan or a start to bring back; the save is
    CHECK(mode(LOGIN) == -1);
    CHECK(stored(LOGIN) == nil);
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([stored(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    end();
}

static void forgetting_a_file_outside_the_private_set_does_nothing(void)
{
    // Arrange
    begin("forget-other");
    writeFile(@"Data/Saves/eeprom.bin", @"saved game");
    portTvosStoreRestore(sRoot.UTF8String);

    // Act: only a private file can be forgotten; a save is never removed this way
    portTvosStoreForget("Data/Saves/eeprom.bin");
    portTvosStoreForget(NULL);

    // Assert
    CHECK([readFile(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
    CHECK([stored(@"Data/Saves/eeprom.bin") isEqualToString:@"saved game"]);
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

void tvosStoreLoginCases(void)
{
    login_is_restored_private();
    a_saved_login_is_stored_at_once();
    a_logout_leaves_nothing_to_restore();
    a_logout_after_a_start_with_a_stored_login();
    a_logout_forgets_a_login_the_full_store_refused();
    forgetting_removes_a_login_a_purge_recovery_put_back();
    forgetting_a_file_outside_the_private_set_does_nothing();
    a_logout_just_after_a_purge_is_not_undone();
    a_purge_brings_the_login_back();
    a_badge_is_not_stored();
    a_full_store_refuses_the_login_and_says_so();
}
