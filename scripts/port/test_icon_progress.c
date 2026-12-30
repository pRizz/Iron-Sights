/* The weapon icon progress screen's model (FORK-019,
 * scripts/port/apple_tv_icon_overlay.md): port/src/port_icon_progress.c,
 * which turns the in-process icon stage's events into what the tvOS
 * progress screen shows. Run by scripts/port/test_icon_progress.sh. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_icon_compare.h"
#include "port_icon_progress.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_icon_progress: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            exit(1); \
        } \
    } while (0)

static void begin_shows_zero_of_total(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    char label[64];

    // Act
    portIconProgressBegin(&progress, 38);

    // Assert
    CHECK(progress.visible);
    CHECK(portIconProgressLabel(&progress, label, sizeof label));
    CHECK(strcmp(label, "Preparing weapon icons 0/38") == 0);
    CHECK(portIconProgressFraction(&progress) == 0.0f);
}

static void step_updates_label_and_bar(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    char label[64];
    portIconProgressBegin(&progress, 38);

    // Act
    portIconProgressStep(&progress, 12);

    // Assert
    CHECK(portIconProgressLabel(&progress, label, sizeof label));
    CHECK(strcmp(label, "Preparing weapon icons 12/38") == 0);
    CHECK(fabsf(portIconProgressFraction(&progress) - 12.0f / 38.0f) < 1e-6f);
}

static void step_clamps_to_range(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    portIconProgressBegin(&progress, 38);

    // Act
    portIconProgressStep(&progress, 40);
    const int high = progress.completed;
    portIconProgressStep(&progress, -1);
    const int low = progress.completed;

    // Assert
    CHECK(high == 38);
    CHECK(low == 0);
}

static void end_hides_after_any_finish(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    char label[64] = "stale";
    portIconProgressBegin(&progress, 38);
    portIconProgressStep(&progress, 5);

    // Act
    portIconProgressEnd(&progress);

    // Assert
    CHECK(!progress.visible);
    CHECK(!portIconProgressLabel(&progress, label, sizeof label));
    CHECK(label[0] == '\0');
}

static void step_after_end_stays_hidden(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    portIconProgressBegin(&progress, 38);
    portIconProgressEnd(&progress);

    // Act
    portIconProgressStep(&progress, 38);

    // Assert
    CHECK(!progress.visible);
}

static void label_fits_a_small_buffer(void)
{
    // Arrange
    PortIconProgress progress = { 0 };
    char label[12];
    memset(label, 'x', sizeof label);
    portIconProgressBegin(&progress, 38);

    // Act
    portIconProgressLabel(&progress, label, 8);

    // Assert
    CHECK(strlen(label) == 7);
    CHECK(label[8] == 'x');
}

static void no_total_gives_an_empty_bar(void)
{
    // Arrange
    PortIconProgress progress = { 0 };

    // Act
    portIconProgressBegin(&progress, 0);

    // Assert
    CHECK(portIconProgressFraction(&progress) == 0.0f);
}

static void a_late_step_after_the_stage_shows_nothing(void)
{
    // Arrange: a step read while the stage ran, applied after it ended
    PortIconProgress progress = { 0 };
    portIconProgressBegin(&progress, 38);
    portIconProgressStep(&progress, 5);

    // Act
    const int while_busy = portIconProgressShows(&progress, 1);
    const int after_end = portIconProgressShows(&progress, 0);

    // Assert
    CHECK(while_busy);
    CHECK(!after_end);
}

static void a_stray_pixel_is_the_same_picture(void)
{
    // Arrange: what Apple's graphics do to a pixel now and then
    unsigned char first[1200] = { 0 }, repeat[1200] = { 0 };
    repeat[600] = 36;
    repeat[601] = 1;

    // Act
    const PortIconDifference same = portIconCompare(first, first, sizeof(first));
    const PortIconDifference stray = portIconCompare(first, repeat, sizeof(first));

    // Assert
    CHECK(same.values == 0 && same.total == 0 && same.most == 0 && portIconSamePicture(same));
    CHECK(stray.values == 2 && stray.total == 37 && stray.most == 36 && portIconSamePicture(stray));
}

static void a_changed_picture_is_refused(void)
{
    // Arrange: a few pixels far off, and many a step off (a texture that came late)
    unsigned char first[1200] = { 0 }, far_off[1200] = { 0 }, many[1200];
    memset(far_off, 255, 6);
    memset(many, 1, sizeof(many));

    // Act
    const PortIconDifference few = portIconCompare(first, far_off, sizeof(first));
    const PortIconDifference all = portIconCompare(many, first, sizeof(first));

    // Assert
    CHECK(few.values == 6 && !portIconSamePicture(few));
    CHECK(all.values == sizeof(many) && all.most == 1 && !portIconSamePicture(all));
}

int main(void)
{
    begin_shows_zero_of_total();
    step_updates_label_and_bar();
    step_clamps_to_range();
    end_hides_after_any_finish();
    step_after_end_stays_hidden();
    label_fits_a_small_buffer();
    no_total_gives_an_empty_bar();
    a_late_step_after_the_stage_shows_nothing();
    a_stray_pixel_is_the_same_picture();
    a_changed_picture_is_refused();
    return 0;
}
