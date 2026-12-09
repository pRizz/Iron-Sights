/* The tvOS app's data root (TV-003 Task 1, scripts/port/apple_tv_tv_003.md):
 * port/src/port_macos_data.c compiled with GE_TVOS, as the tvOS trees compile
 * it. A tvOS app is a flat bundle, <x>.app/<executable>, whose folder is
 * read-only on a device; its root is <home>/Library/Caches/Iron Sights/, the
 * one folder a tvOS app may write (the store, Task 3, keeps the saves).
 * Run by scripts/port/test_macos_host.sh on the Mac. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_tvos_root: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define APP "/private/var/containers/Bundle/Application/0A1B/IronSights.app/"
#define HOME "/private/var/mobile/Containers/Data/Application/2C3D"

static void a_flat_bundle_is_its_own_resources(void)
{
    char out[1024];

    // Act
    const size_t length = portMacBundleResources(APP "IronSights", out, sizeof(out));

    // Assert
    CHECK(length == strlen(APP));
    CHECK(strcmp(out, APP) == 0);
}

static void a_bare_executable_has_no_resources(void)
{
    char out[1024];

    // Act / Assert
    CHECK(portMacBundleResources("/Users/me/build/tvos/video/IronSights", out, sizeof(out)) == 0);
    CHECK(portMacBundleResources(APP "Data/IronSights", out, sizeof(out)) == 0);
}

static void a_macos_bundle_is_not_a_tvos_one(void)
{
    char out[1024];

    // Act / Assert
    CHECK(portMacBundleResources("/Applications/Iron Sights.app/Contents/MacOS/IronSights", out,
                                 sizeof(out)) == 0);
}

static void the_player_folder_is_in_the_caches(void)
{
    char out[1024];

    // Act
    const size_t length = portMacPlayerFolder(HOME, out, sizeof(out));

    // Assert
    CHECK(strcmp(out, HOME "/Library/Caches/Iron Sights/") == 0);
    CHECK(length == strlen(out));
}

static void a_relative_home_has_no_player_folder(void)
{
    char out[1024];

    // Act / Assert
    CHECK(portMacPlayerFolder("var/mobile", out, sizeof(out)) == 0);
}

int main(void)
{
    a_flat_bundle_is_its_own_resources();
    a_bare_executable_has_no_resources();
    a_macos_bundle_is_not_a_tvos_one();
    the_player_folder_is_in_the_caches();
    a_relative_home_has_no_player_folder();
    puts("test_tvos_root: PASS");
    return 0;
}
