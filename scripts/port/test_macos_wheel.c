/* The wheel with a Shift key held (port/src/port_macos.c,
 * portMacWheelNotches): AppKit turns a wheel moved up or down into a
 * sideways one while Shift is held, so SDL's event has the notch in x,
 * negated, and 0 in y. The Mouse Wheel Up and Down binds must still get it,
 * or the weapon cannot be changed while the Walk key (Left Shift by
 * default) is held. scripts/port/test_macos_host.sh builds and runs this. */
#include <stdio.h>
#include <stdlib.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_wheel: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

static void plainWheelIsUnchanged(void)
{
    puts("without Shift the notches are the event's y");
    /* Act and assert */
    CHECK(portMacWheelNotches(0, 1, 0) == 1);
    CHECK(portMacWheelNotches(0, -1, 0) == -1);
    CHECK(portMacWheelNotches(0, 0, 0) == 0);
}

static void shiftWheelUpIsUp(void)
{
    puts("with Shift, a wheel turned up (SDL x -1, y 0) is one notch up");
    /* Act and assert */
    CHECK(portMacWheelNotches(-1, 0, 1) == 1);
}

static void shiftWheelDownIsDown(void)
{
    puts("with Shift, a wheel turned down (SDL x +1, y 0) is one notch down");
    /* Act and assert */
    CHECK(portMacWheelNotches(1, 0, 1) == -1);
}

static void sidewaysWithoutShiftIsNothing(void)
{
    puts("without Shift, a sideways wheel is no notch");
    /* Act and assert */
    CHECK(portMacWheelNotches(1, 0, 0) == 0);
    CHECK(portMacWheelNotches(-3, 0, 0) == 0);
}

static void shiftKeepsARealVerticalNotch(void)
{
    puts("with Shift, an event that still has a y keeps it");
    /* Act and assert */
    CHECK(portMacWheelNotches(2, -1, 1) == -1);
    CHECK(portMacWheelNotches(0, 1, 1) == 1);
}

int main(void)
{
    plainWheelIsUnchanged();
    sidewaysWithoutShiftIsNothing();
    shiftKeepsARealVerticalNotch();
    shiftWheelUpIsUp();
    shiftWheelDownIsDown();
    puts("test_macos_wheel: PASS");
    return 0;
}
