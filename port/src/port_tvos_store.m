/* The tvOS store (TV-003 Task 3): see port/include/port_tvos_store.h. */
#import <Foundation/Foundation.h>
#include <TargetConditionals.h>

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "port_tvos_store.h"

extern void portConLogf(const char *fmt, ...);

#define STORE_LIMIT (400 * 1024)
/* The room the records always leave for the settings, saves, profiles and
 * layouts (owner decision, 2026-12-09): a record file is stored only while
 * the values stay under STORE_LIMIT - RECORDS_RESERVE. */
#define RECORDS_RESERVE (128 * 1024)
#define SCAN_SECONDS 2

static NSString *const kPrefix = @"store/";
/* Left in the root by the restore, outside the set: when it is gone, tvOS
 * emptied Library/Caches under the running game, and the stored copies are
 * written back instead of being removed (final review, 2026-12-09). */
static NSString *const kMarker = @".store-root";

/* The folders whose files of one extension are in the set ("" takes any). */
static const struct
{
    NSString *folder;
    NSString *extension;
} kFolders[] = {
    { @"Data/Saves", @"" },
    { @"Data/Devices", @"gedevice" },
    { @"Data/Profiles", @"geprofile" },
    { @"Data/Profiles", @"gestats" },
    { @"Data/MatchSettings", @"gemp" },
    { @"Data/WeaponSets", @"gewset" },
};
static NSString *const kRootFiles[] = { @"midas.ini", @"gamecontrolleruser.txt" };
/* Files of the set that are the player's alone: written back with mode 600
 * in a folder of mode 700. The RetroAchievements login (RA-TV, FORK-136;
 * port_ra_login.c) is in every Apple TV build's set, so one built without
 * the client keeps a stored login. The badge pictures beside it are not
 * stored: the game fetches them again. */
static NSString *const kPrivateFiles[] = { @"Data/RetroAchievements/login.ini" };
/* Statistics and records: kept while there is room, after everything else. */
static NSString *const kRecords[] = {
    @"Data/Saves/missionstats.ini",
    @"Data/Saves/reinforcementrecords.ini",
    @"Data/Saves/headshots.ini",
    @"Data/Saves/whats_new_seen.txt",
};

static NSUserDefaults *sDefaults;
static NSString *sRoot;
static NSObject *sLock;
/* Per relative path: the size and time last scanned, last stored, and last
 * refused for the limit; and how many scans in a row found a stored file
 * missing. */
static NSMutableDictionary<NSString *, NSString *> *sSeen;
static NSMutableDictionary<NSString *, NSString *> *sPushed;
static NSMutableDictionary<NSString *, NSString *> *sRefused;
static NSMutableDictionary<NSString *, NSNumber *> *sMissing;
static dispatch_source_t sTimer;
static volatile int sLimitWarned;

#if TARGET_OS_TV || TARGET_OS_IOS
#define LIMIT_NOTIFICATION NSUserDefaultsSizeLimitExceededNotification
#else /* the test's macOS has no such constant; tvOS posts this name */
#define LIMIT_NOTIFICATION @"NSUserDefaultsSizeLimitExceededNotification"
#endif

static NSUserDefaults *defaults(void)
{
    return sDefaults != nil ? sDefaults : [NSUserDefaults standardUserDefaults];
}

void portTvosStoreUseSuite(const char *name)
{
    sDefaults = name != NULL ? [[NSUserDefaults alloc] initWithSuiteName:@(name)] : nil;
}

static BOOL isPrivate(NSString *relative)
{
    size_t i;

    for (i = 0; i < sizeof(kPrivateFiles) / sizeof(kPrivateFiles[0]); i++)
    {
        if ([relative isEqualToString:kPrivateFiles[i]])
        {
            return YES;
        }
    }
    return NO;
}

static BOOL inSet(NSString *relative)
{
    size_t i;

    if ([relative containsString:@".."] || [relative hasPrefix:@"/"])
    {
        return NO;
    }
    if (isPrivate(relative))
    {
        return YES;
    }
    for (i = 0; i < sizeof(kRootFiles) / sizeof(kRootFiles[0]); i++)
    {
        if ([relative isEqualToString:kRootFiles[i]])
        {
            return YES;
        }
    }
    for (i = 0; i < sizeof(kFolders) / sizeof(kFolders[0]); i++)
    {
        NSString *name = relative.lastPathComponent;
        if ([relative.stringByDeletingLastPathComponent isEqualToString:kFolders[i].folder] &&
            ![name hasPrefix:@"."] &&
            (kFolders[i].extension.length == 0 || [name.pathExtension isEqualToString:kFolders[i].extension]))
        {
            return YES;
        }
    }
    return NO;
}

static BOOL isRecord(NSString *relative)
{
    size_t i;

    for (i = 0; i < sizeof(kRecords) / sizeof(kRecords[0]); i++)
    {
        if ([relative isEqualToString:kRecords[i]])
        {
            return YES;
        }
    }
    return NO;
}

/* A stored value, decompressed; nil when there is none or it is damaged. */
static NSData *storedFile(NSString *relative)
{
    NSData *value = [defaults() dataForKey:[kPrefix stringByAppendingString:relative]];

    return [value decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmLZFSE error:nil];
}

/* The size and modification time of a regular file, or nil. */
static NSString *signature(NSString *relative)
{
    struct stat info;

    if (stat([sRoot stringByAppendingString:relative].fileSystemRepresentation, &info) != 0 ||
        !S_ISREG(info.st_mode))
    {
        return nil;
    }
    return [NSString stringWithFormat:@"%lld:%ld.%ld", (long long) info.st_size, (long) info.st_mtimespec.tv_sec,
                                      (long) info.st_mtimespec.tv_nsec];
}

/* Each file of the set under the root, with its signature. */
static NSDictionary<NSString *, NSString *> *filesOnDisk(void)
{
    NSMutableDictionary<NSString *, NSString *> *files = [NSMutableDictionary dictionary];
    NSFileManager *manager = [NSFileManager defaultManager];
    NSMutableSet<NSString *> *folders = [NSMutableSet set];
    size_t i;

    for (i = 0; i < sizeof(kRootFiles) / sizeof(kRootFiles[0]); i++)
    {
        NSString *sig = signature(kRootFiles[i]);
        if (sig != nil)
        {
            files[kRootFiles[i]] = sig;
        }
    }
    for (i = 0; i < sizeof(kPrivateFiles) / sizeof(kPrivateFiles[0]); i++)
    {
        NSString *sig = signature(kPrivateFiles[i]);
        if (sig != nil)
        {
            files[kPrivateFiles[i]] = sig;
        }
    }
    for (i = 0; i < sizeof(kFolders) / sizeof(kFolders[0]); i++)
    {
        [folders addObject:kFolders[i].folder];
    }
    for (NSString *folder in folders)
    {
        for (NSString *name in [manager contentsOfDirectoryAtPath:[sRoot stringByAppendingString:folder] error:nil])
        {
            NSString *relative = [folder stringByAppendingPathComponent:name];
            NSString *sig = inSet(relative) ? signature(relative) : nil;
            if (sig != nil)
            {
                files[relative] = sig;
            }
        }
    }
    return files;
}

/* The bytes of every stored (compressed) value. */
static NSUInteger storedBytes(void)
{
    NSUInteger total = 0;

    for (NSString *key in defaults().dictionaryRepresentation)
    {
        if ([key hasPrefix:kPrefix])
        {
            total += [defaults() dataForKey:key].length;
        }
    }
    return total;
}

/* Stores RELATIVE, read now and compressed, as SIG; returns YES when the
 * store holds it. */
static BOOL push(NSString *relative, NSString *sig)
{
    NSString *key = [kPrefix stringByAppendingString:relative];
    NSData *data = [NSData dataWithContentsOfFile:[sRoot stringByAppendingString:relative]];
    NSData *old = [defaults() dataForKey:key];
    NSData *value;
    NSUInteger limit = isRecord(relative) ? STORE_LIMIT - RECORDS_RESERVE : STORE_LIMIT;

    if (data == nil)
    {
        return NO;
    }
    if (![data isEqualToData:storedFile(relative)])
    {
        value = [data compressedDataUsingAlgorithm:NSDataCompressionAlgorithmLZFSE error:nil];
        if (value == nil || storedBytes() - old.length + value.length > limit)
        {
            if (![sRefused[relative] isEqualToString:sig])
            {
                portConLogf("ge: store: full: %s (%lu bytes compressed) would pass %lu KB; its earlier copy is "
                            "kept\n",
                            relative.UTF8String, (unsigned long) value.length, (unsigned long) (limit / 1024));
            }
            sRefused[relative] = sig;
            return NO;
        }
        [defaults() setObject:value forKey:key];
    }
    sPushed[relative] = sig;
    [sRefused removeObjectForKey:relative];
    return YES;
}

/* Removes the stored copy of each stored file missing from FILES once it has
 * been missing for SCANS scans in a row. */
static void mirrorRemovals(NSDictionary<NSString *, NSString *> *files, int scans)
{
    for (NSString *relative in sPushed.allKeys)
    {
        if (files[relative] != nil)
        {
            [sMissing removeObjectForKey:relative];
            continue;
        }
        int missing = sMissing[relative].intValue + 1;
        sMissing[relative] = @(missing);
        if (missing >= scans)
        {
            [defaults() removeObjectForKey:[kPrefix stringByAppendingString:relative]];
            [sPushed removeObjectForKey:relative];
            [sMissing removeObjectForKey:relative];
        }
    }
}

/* Writes DATA to FULL, a file of the player's alone, in a folder that is. */
static BOOL writePrivate(NSData *data, NSString *full)
{
    NSFileManager *manager = [NSFileManager defaultManager];
    NSString *folder = full.stringByDeletingLastPathComponent;

    [manager createDirectoryAtPath:folder.stringByDeletingLastPathComponent withIntermediateDirectories:YES
                        attributes:nil error:nil];
    [manager createDirectoryAtPath:folder withIntermediateDirectories:NO
                        attributes:@{ NSFilePosixPermissions : @0700 } error:nil];
    [manager setAttributes:@{ NSFilePosixPermissions : @0700 } ofItemAtPath:folder error:nil];
    return [manager createFileAtPath:full contents:data attributes:@{ NSFilePosixPermissions : @0600 }];
}

/* Writes each stored file missing from the root; returns how many. */
static int restoreMissing(void)
{
    NSFileManager *manager = [NSFileManager defaultManager];
    int restored = 0;

    for (NSString *key in defaults().dictionaryRepresentation)
    {
        NSString *relative = [key hasPrefix:kPrefix] ? [key substringFromIndex:kPrefix.length] : nil;
        NSString *full = [sRoot stringByAppendingString:relative ?: @""];
        NSData *data = relative != nil ? storedFile(relative) : nil;
        if (data == nil || !inSet(relative) || [manager fileExistsAtPath:full])
        {
            continue;
        }
        if (!isPrivate(relative))
        {
            [manager createDirectoryAtPath:full.stringByDeletingLastPathComponent withIntermediateDirectories:YES
                                attributes:nil error:nil];
        }
        if (isPrivate(relative) ? writePrivate(data, full) : [data writeToFile:full atomically:YES])
        {
            restored++;
        }
        else
        {
            portConLogf("ge: store: could not restore %s\n", relative.UTF8String);
        }
    }
    [[NSData data] writeToFile:[sRoot stringByAppendingString:kMarker] atomically:YES];
    return restored;
}

/* GE_TVOS_PURGE names when a check empties the root (TV-004 Task 5). */
static BOOL purgeAt(const char *when)
{
    const char *purge = getenv("GE_TVOS_PURGE");

    return purge != NULL && strcmp(purge, when) == 0;
}

/* Removes the stored files and the marker from the root, as a purge would. */
static void purgeForCheck(const char *when)
{
    NSFileManager *manager = [NSFileManager defaultManager];
    int removed = 0;

    for (NSString *relative in filesOnDisk())
    {
        removed += [manager removeItemAtPath:[sRoot stringByAppendingString:relative] error:nil] ? 1 : 0;
    }
    [manager removeItemAtPath:[sRoot stringByAppendingString:kMarker] error:nil];
    portConLogf("ge: store: GE_TVOS_PURGE=%s removed %d files\n", when, removed);
}

/* Registered once: tvOS warns at 512 KB and ends the app at 1 MB. The store
 * stays under STORE_LIMIT, so a warning means something else filled them. */
static void watchLimit(void)
{
    static dispatch_once_t once;

    dispatch_once(&once, ^{
      [[NSNotificationCenter defaultCenter] addObserverForName:LIMIT_NOTIFICATION
                                                        object:nil
                                                         queue:nil
                                                    usingBlock:^(NSNotification *note) {
                                                      (void) note;
                                                      sLimitWarned = 1;
                                                      portConLogf("ge: store: the system warned at its limit "
                                                                  "(%lu bytes stored)\n",
                                                                  (unsigned long) storedBytes());
                                                    }];
    });
}

int portTvosStoreLimitWarned(void)
{
    return sLimitWarned;
}

/* After a purge under the running game: the files back, no removal counted. */
static void recoverFromPurge(void)
{
    if ([[NSFileManager defaultManager] fileExistsAtPath:[sRoot stringByAppendingString:kMarker]])
    {
        return;
    }
    [sMissing removeAllObjects];
    portConLogf("ge: store: the root was emptied; restored %d files\n", restoreMissing());
}

void portTvosStoreRestore(const char *root)
{
    int restored;
    int pushed = 0;

    sLock = sLock != nil ? sLock : [NSObject new];
    @synchronized(sLock)
    {
        sRoot = @(root);
        sSeen = [NSMutableDictionary dictionary];
        sPushed = [NSMutableDictionary dictionary];
        sRefused = [NSMutableDictionary dictionary];
        sMissing = [NSMutableDictionary dictionary];
        watchLimit();
        if (purgeAt("start"))
        {
            purgeForCheck("start");
        }
        restored = restoreMissing();
        NSDictionary<NSString *, NSString *> *files = filesOnDisk();
        for (NSString *relative in files)
        {
            BOOL same = [storedFile(relative)
                isEqualToData:[NSData dataWithContentsOfFile:[sRoot stringByAppendingString:relative]]];
            if (same)
            {
                sPushed[relative] = files[relative];
            }
            else if (push(relative, files[relative]))
            {
                pushed++;
            }
            sSeen[relative] = files[relative];
        }
        portConLogf("ge: store: restored %d, pushed %d, %lu bytes\n", restored, pushed,
                    (unsigned long) storedBytes());
    }
}

void portTvosStoreScanOnce(void)
{
    if (sLock == nil)
    {
        return;
    }
    @synchronized(sLock)
    {
        recoverFromPurge();
        NSDictionary<NSString *, NSString *> *files = filesOnDisk();
        for (NSString *relative in files)
        {
            NSString *sig = files[relative];
            if ([sSeen[relative] isEqualToString:sig] && ![sPushed[relative] isEqualToString:sig] &&
                ![sRefused[relative] isEqualToString:sig])
            {
                push(relative, sig);
            }
        }
        sSeen = [files mutableCopy];
        mirrorRemovals(files, 2);
    }
}

void portTvosStoreFlush(void)
{
    if (sLock == nil)
    {
        return;
    }
    @synchronized(sLock)
    {
        recoverFromPurge();
        NSDictionary<NSString *, NSString *> *files = filesOnDisk();
        for (NSString *relative in files)
        {
            NSString *sig = files[relative];
            if (![sPushed[relative] isEqualToString:sig] && ![sRefused[relative] isEqualToString:sig])
            {
                push(relative, sig);
            }
        }
        sSeen = [files mutableCopy];
        mirrorRemovals(files, 1);
    }
}

void portTvosStoreForget(const char *relative)
{
    if (sLock == nil || relative == NULL)
    {
        return;
    }
    @synchronized(sLock)
    {
        NSString *name = @(relative);

        if (name == nil || !isPrivate(name))
        {
            return;
        }
        /* Under the lock, so a scan cannot write the file back from the
         * stored copy, or store the file again, between the two. */
        [[NSFileManager defaultManager] removeItemAtPath:[sRoot stringByAppendingString:name] error:nil];
        [defaults() removeObjectForKey:[kPrefix stringByAppendingString:name]];
        [sPushed removeObjectForKey:name];
        [sRefused removeObjectForKey:name];
        [sMissing removeObjectForKey:name];
        [sSeen removeObjectForKey:name];
    }
}

void portTvosStoreForeground(void)
{
    if (sLock == nil || !purgeAt("resume"))
    {
        return;
    }
    @synchronized(sLock)
    {
        purgeForCheck("resume");
    }
}

static void flushAtExit(void)
{
    portTvosStoreFlush();
}

void portTvosStoreStart(const char *root)
{
    (void) root; /* portTvosStoreRestore named it */
    if (sTimer != nil)
    {
        return;
    }
    sTimer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0,
                                    dispatch_get_global_queue(QOS_CLASS_UTILITY, 0));
    dispatch_source_set_timer(sTimer, dispatch_time(DISPATCH_TIME_NOW, SCAN_SECONDS * NSEC_PER_SEC),
                              SCAN_SECONDS * NSEC_PER_SEC, NSEC_PER_SEC / 4);
    dispatch_source_set_event_handler(sTimer, ^{
      portTvosStoreScanOnce();
    });
    dispatch_resume(sTimer);
    atexit(flushAtExit);
}
