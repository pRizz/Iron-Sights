/* Leaving and coming back on tvOS (TV-003 Task 6,
 * scripts/port/apple_tv_tv_003.md): port/src/port_tvos_life.c, which
 * decides when the game waits in the background, when play opens the watch
 * and where the remote's Menu reaches the Home screen. Run by
 * scripts/port/test_tvos_life.sh. */
#include <stdio.h>
#include <stdlib.h>

#include "port_tvos_life.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_tvos_life: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            exit(1); \
        } \
    } while (0)

static void the_background_waits(void)
{
    // Arrange
    PortTvosLife life = { 0 };

    // Act
    portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);

    // Assert
    CHECK(portTvosLifeWaiting(&life));
}

static void resigning_active_alone_does_not_wait(void)
{
    PortTvosLife life = { 0 };

    portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);

    CHECK(!portTvosLifeWaiting(&life));
}

static void the_foreground_ends_the_wait(void)
{
    // Arrange
    PortTvosLife life = { 0 };
    portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);

    // Act
    portTvosLifeEvent(&life, PORT_TVOS_WILL_FOREGROUND);

    // Assert
    CHECK(!portTvosLifeWaiting(&life));
}

static void becoming_active_ends_the_wait(void)
{
    // Arrange
    PortTvosLife life = { 0 };
    portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);

    // Act
    portTvosLifeEvent(&life, PORT_TVOS_DID_FOREGROUND);

    // Assert
    CHECK(!portTvosLifeWaiting(&life));
}

static void an_event_sent_twice_is_taken_once(void)
{
    // Arrange (SDL3 sends each event twice: UPS-004)
    PortTvosLife life = { 0 };

    // Act
    const int first = portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    (void) portTvosLifeStartHeld(&life, 1);
    portTvosLifeTick(&life);
    portTvosLifeTick(&life);
    const int second = portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    const int held_again = portTvosLifeStartHeld(&life, 1);
    const int next = portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);
    const int next_again = portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);

    // Assert
    CHECK(first && !second && !held_again);
    CHECK(next && !next_again && portTvosLifeWaiting(&life));
}

static void leaving_again_after_a_return_is_taken(void)
{
    // Arrange
    PortTvosLife life = { 0 };

    (void) portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    (void) portTvosLifeEvent(&life, PORT_TVOS_DID_FOREGROUND);
    (void) portTvosLifeStartHeld(&life, 0);

    // Act
    const int again = portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);

    // Assert
    CHECK(again && portTvosLifeStartHeld(&life, 1));
}

static PortTvosLife came_back(void)
{
    PortTvosLife life = { 0 };

    portTvosLifeEvent(&life, PORT_TVOS_WILL_BACKGROUND);
    portTvosLifeEvent(&life, PORT_TVOS_DID_BACKGROUND);
    portTvosLifeEvent(&life, PORT_TVOS_WILL_FOREGROUND);
    portTvosLifeEvent(&life, PORT_TVOS_DID_FOREGROUND);
    return life;
}

static void leaving_presses_start_in_live_play(void)
{
    // Arrange
    PortTvosLife life = came_back();

    // Act
    const int held = portTvosLifeStartHeld(&life, 1);

    // Assert
    CHECK(held);
}

static void the_start_press_lasts_two_ticks(void)
{
    // Arrange
    PortTvosLife life = came_back();
    (void) portTvosLifeStartHeld(&life, 1);

    // Act
    portTvosLifeTick(&life);
    const int after_one = portTvosLifeStartHeld(&life, 1);
    portTvosLifeTick(&life);
    const int after_two = portTvosLifeStartHeld(&life, 1);

    // Assert
    CHECK(after_one);
    CHECK(!after_two);
}

static void leaving_outside_live_play_is_dropped(void)
{
    // Arrange
    PortTvosLife life = came_back();

    // Act
    const int locked = portTvosLifeStartHeld(&life, 0);
    const int live_later = portTvosLifeStartHeld(&life, 1);

    // Assert
    CHECK(!locked);
    CHECK(!live_later);
}

static void staying_presses_nothing(void)
{
    PortTvosLife life = { 0 };

    CHECK(!portTvosLifeStartHeld(&life, 1));
}

static void menu_reaches_home_on_the_intro_screens(void)
{
    CHECK(portTvosHomeMenuAllowed(1, 0));
}

static void menu_reaches_home_on_the_idle_files_screen(void)
{
    CHECK(portTvosHomeMenuAllowed(0, 1));
}

static void menu_stays_in_the_game_elsewhere(void)
{
    CHECK(!portTvosHomeMenuAllowed(0, 0));
}

int main(void)
{
    the_background_waits();
    resigning_active_alone_does_not_wait();
    the_foreground_ends_the_wait();
    becoming_active_ends_the_wait();
    leaving_presses_start_in_live_play();
    the_start_press_lasts_two_ticks();
    leaving_outside_live_play_is_dropped();
    staying_presses_nothing();
    an_event_sent_twice_is_taken_once();
    leaving_again_after_a_return_is_taken();
    menu_reaches_home_on_the_intro_screens();
    menu_reaches_home_on_the_idle_files_screen();
    menu_stays_in_the_game_elsewhere();
    puts("test_tvos_life: 13 cases");
    return 0;
}
