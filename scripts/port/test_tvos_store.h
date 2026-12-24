/* Shared by the tvOS store's two test files: test_tvos_store.m has these
 * helpers and the store's own cases, test_tvos_store_login.m the
 * achievements login's (RA-TV, FORK-136). */
#ifndef TEST_TVOS_STORE_H
#define TEST_TVOS_STORE_H

#import <Foundation/Foundation.h>

#include <stdio.h>
#include <stdlib.h>

/* What the store logged in this case, the case's root folder (with its
 * closing slash) and its defaults suite. */
extern char sLog[8192];
extern NSString *sRoot;
extern NSString *sSuite;

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_tvos_store: FAILED %s:%d: %s\nlog:\n%s", __FILE__, __LINE__, #cond, sLog); \
            exit(1); \
        } \
    } while (0)

/* A case's own root and suite, and their removal. */
void begin(const char *name);
void end(void);
NSUserDefaults *suite(void);

/* Files under the root, by their path from it. */
NSString *path(NSString *relative);
void writeData(NSString *relative, NSData *data);
void writeFile(NSString *relative, NSString *text);
NSString *readFile(NSString *relative);

/* KB bytes that do not compress, so their stored size is known. */
NSData *noise(NSUInteger kb);

/* The store's copy of a file: put there as the store keeps it, and read back. */
void store(NSString *relative, NSString *text);
NSData *storedData(NSString *relative);
NSString *stored(NSString *relative);

/* The achievements login's cases (test_tvos_store_login.m). */
void tvosStoreLoginCases(void);

#endif
