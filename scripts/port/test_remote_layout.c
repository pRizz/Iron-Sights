/* The Siri Remote as a controller on a device (TV-003 Task 5,
 * scripts/port/apple_tv_tv_003.md): port/src/port_remote.c, which tells the
 * remote from other controllers, names its controls and ends a bind capture
 * on Menu, and the Apple Remote line of tools/gamecontrollerdefault.txt.
 * The shapes are SDL 2.32.10's for tvOS 14 and later (SDL_mfijoystick.m:
 * every controller read through its physical input profile is vendor 0x05AC
 * product 4; the remote's touch surface is leftx/lefty, its click a (the
 * second-generation remote's centre click; its ring is the d-pad), Menu b,
 * Play/Pause x). The tvOS simulator has no remote controller: its remote
 * arrives as keys, which drive a virtual remote of the same shape
 * (port/src/port_tvos_remote.c), so the key core is tested here too. Run by
 * scripts/port/test_remote_layout.sh. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_remote.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_remote_layout: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            exit(1); \
        } \
    } while (0)

static char sLine[4096];

/* Reads the Apple Remote line of LAYOUTS into sLine. */
static void readRemoteLine(const char *layouts)
{
    FILE *file = fopen(layouts, "r");
    char line[4096];

    CHECK(file != NULL);
    sLine[0] = '\0';
    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (strncmp(line, "Apple Remote |", 14) == 0)
        {
            snprintf(sLine, sizeof(sLine), "%s", line);
            break;
        }
    }
    fclose(file);
    CHECK(sLine[0] != '\0');
}

/* FORK-133: no shipped layout binds Classic Mode to a button (it was the
 * Standard layouts' left shoulder until 2026-12-19). */
static void no_shipped_layout_binds_classic_mode(const char *layouts)
{
    FILE *file = fopen(layouts, "r");
    char line[4096];
    int layoutLines = 0;

    CHECK(file != NULL);
    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (line[0] == '#' || strchr(line, '|') == NULL)
        {
            continue;
        }
        layoutLines++;
        CHECK(strstr(line, "classic_toggle=") == NULL);
    }
    fclose(file);
    CHECK(layoutLines >= 6); /* the three Standard and three Pro layouts at least */
}

/* FORK-136: the three Standard layouts put Achievement Challenges on the
 * left shoulder, which does nothing else in play there, and no other layout
 * binds it. */
static void standard_layouts_bind_achievement_challenges(const char *layouts)
{
    FILE *file = fopen(layouts, "r");
    char line[4096];
    int standard = 0;

    CHECK(file != NULL);
    while (fgets(line, sizeof(line), file) != NULL)
    {
        const char *bar = strchr(line, '|');
        const int isStandard = bar != NULL && bar - line >= 9 && strncmp(bar - 9, "Standard ", 9) == 0;

        if (line[0] == '#' || bar == NULL)
        {
            continue;
        }
        if (isStandard)
        {
            standard++;
            CHECK(strstr(line, "; achievement_challenges=leftshoulder") != NULL);
            CHECK(strstr(line, "prev_weapon=leftshoulder") == NULL); /* nothing else in play is on it */
        }
        else
        {
            CHECK(strstr(line, "achievement_challenges=") == NULL);
        }
    }
    fclose(file);
    CHECK(standard == 3);
}

/* 1 when the line's bindings hold exactly KEY=VALUE as one entry. */
static int binds(const char *key, const char *value)
{
    char want[128];
    const char *at = strrchr(sLine, '|');
    size_t length;

    snprintf(want, sizeof(want), "%s=%s", key, value);
    length = strlen(want);
    for (at = at + 1; *at != '\0'; at++)
    {
        while (*at == ' ' || *at == ';')
        {
            at++;
        }
        if (strncmp(at, want, length) == 0 && (at[length] == ';' || at[length] == '\n' || at[length] == '\0'))
        {
            return 1;
        }
        at = strchr(at, ';');
        if (at == NULL)
        {
            return 0;
        }
    }
    return 0;
}

static void remote_term_matches_the_remote_only(void)
{
    // Arrange: vendor, a right stick, a Start button
    // Act / Assert
    CHECK(portRemoteShape(0x05AC, 0, 0) == 1);  /* the Siri Remote */
    CHECK(portRemoteShape(0x05AC, 1, 1) == 0);  /* the simulator's 'Gamepad', any profile pad */
    CHECK(portRemoteShape(0x054C, 1, 1) == 0);  /* a DualSense */
    CHECK(portRemoteShape(0x045E, 1, 1) == 0);  /* an Xbox pad */
    CHECK(portRemoteShape(0x057E, 0, 0) == 0);  /* a Joy-Con, no stick pair and no Start of its own */
}

static void the_line_carries_the_remote_term(void)
{
    // Act
    const char *terms = strchr(sLine, '|');

    // Assert
    CHECK(terms != NULL && strstr(terms, " remote") != NULL && strstr(terms, "n64") != NULL);
}

static void play_pause_is_start(void)
{
    // Act / Assert
    CHECK(binds("start", "x"));
}

static void menu_is_menu_back(void)
{
    // Act / Assert
    CHECK(binds("menu_back", "b"));
    CHECK(binds("b", "b"));
}

static void select_is_menu_accept(void)
{
    // Act / Assert: and the click fires, the N64's Z
    CHECK(binds("menu_accept", "a"));
    CHECK(binds("z", "a"));
}

static void the_touch_surface_is_the_stick(void)
{
    // Act / Assert
    CHECK(binds("stick_x", "leftx+"));
    CHECK(binds("stick_y", "lefty-"));
}

static void the_ring_is_the_c_buttons(void)
{
    // Act / Assert: in play the clickpad's ring looks and sidesteps, and works the watch
    CHECK(binds("c_up", "dpup"));
    CHECK(binds("c_down", "dpdown"));
    CHECK(binds("c_left", "dpleft"));
    CHECK(binds("c_right", "dpright"));
}

static void the_ring_moves_the_menu_pointer(void)
{
    // Arrange
    int dx = 7;
    int dy = 7;

    // Act / Assert: front.c's pointer reads + as right and down
    CHECK(portRemoteRingPointer(1, 0, 0, 0, &dx, &dy) == 1 && dx == 0 && dy == -PORT_REMOTE_RING_POINTER);
    CHECK(portRemoteRingPointer(0, 1, 0, 0, &dx, &dy) == 1 && dx == 0 && dy == PORT_REMOTE_RING_POINTER);
    CHECK(portRemoteRingPointer(0, 0, 1, 0, &dx, &dy) == 1 && dx == -PORT_REMOTE_RING_POINTER && dy == 0);
    CHECK(portRemoteRingPointer(0, 0, 0, 1, &dx, &dy) == 1 && dx == PORT_REMOTE_RING_POINTER && dy == 0);
    CHECK(portRemoteRingPointer(0, 0, 0, 0, &dx, &dy) == 0 && dx == 0 && dy == 0);
}

static void a_controller_arriving_takes_player_1_from_the_remote(void)
{
    // Act / Assert: the DualSense woke into player 2 while the remote held player 1
    CHECK(portRemoteYieldTo(1, 0, 0) == 0);
}

static void a_second_controller_takes_player_2_from_the_remote(void)
{
    // Act / Assert: controller A is player 1, the remote player 2, B arrives as player 3
    CHECK(portRemoteYieldTo(2, 0, 1) == 1);
}

static void the_remote_arriving_takes_nothing(void)
{
    // Act / Assert
    CHECK(portRemoteYieldTo(1, 1, 1) == -1);
}

static void a_controller_already_ahead_of_the_remote_stays(void)
{
    // Act / Assert: no remote, or the remote already after the arrival
    CHECK(portRemoteYieldTo(2, 0, -1) == -1);
    CHECK(portRemoteYieldTo(0, 0, 1) == -1);
}

static void an_empty_player_1_goes_to_a_controller_before_the_remote(void)
{
    // Act / Assert: player 1's controller went away
    CHECK(portRemoteP1Refill(1, 2) == 1);   /* controller B, then the remote */
    CHECK(portRemoteP1Refill(-1, 1) == 1);  /* the remote alone takes it back */
    CHECK(portRemoteP1Refill(-1, -1) == -1);
}

static void remote_names_its_ring(void)
{
    // Act / Assert
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_DPAD_UP), "Clickpad Up") == 0);
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_DPAD_DOWN), "Clickpad Down") == 0);
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_DPAD_LEFT), "Clickpad Left") == 0);
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_DPAD_RIGHT), "Clickpad Right") == 0);
}

static void remote_names_its_controls(void)
{
    // Act / Assert
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_A), "Select") == 0);
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_B), "Menu") == 0);
    CHECK(strcmp(portRemoteButtonName(PORT_REMOTE_BUTTON_X), "Play/Pause") == 0);
    CHECK(portRemoteButtonName(PORT_REMOTE_BUTTON_X + 1) == NULL);
    CHECK(strcmp(portRemoteAxisName(PORT_REMOTE_AXIS_LEFTX, -1), "Touch Surface Left") == 0);
    CHECK(strcmp(portRemoteAxisName(PORT_REMOTE_AXIS_LEFTX, 1), "Touch Surface Right") == 0);
    CHECK(strcmp(portRemoteAxisName(PORT_REMOTE_AXIS_LEFTY, -1), "Touch Surface Up") == 0);
    CHECK(strcmp(portRemoteAxisName(PORT_REMOTE_AXIS_LEFTY, 1), "Touch Surface Down") == 0);
    CHECK(portRemoteAxisName(PORT_REMOTE_AXIS_LEFTY + 1, 1) == NULL);
}

static void remote_menu_cancels_capture(void)
{
    // Act / Assert: Menu cannot be held, so it can never be a bind worth having
    CHECK(portRemoteCaptureCancels(1, PORT_REMOTE_BUTTON_B) == 1);
    CHECK(portRemoteCaptureCancels(1, PORT_REMOTE_BUTTON_A) == 0);
    CHECK(portRemoteCaptureCancels(0, PORT_REMOTE_BUTTON_B) == 0);
}

static void remote_keys_map_to_the_remote(void)
{
    // Act / Assert
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_RETURN) == PORT_REMOTE_CTL_SELECT);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_ESCAPE) == PORT_REMOTE_CTL_MENU);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_PAUSE) == PORT_REMOTE_CTL_PLAYPAUSE);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_UP) == PORT_REMOTE_CTL_UP);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_DOWN) == PORT_REMOTE_CTL_DOWN);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_LEFT) == PORT_REMOTE_CTL_LEFT);
    CHECK(portRemoteKeyControl(PORT_REMOTE_SC_RIGHT) == PORT_REMOTE_CTL_RIGHT);
    CHECK(portRemoteKeyControl(4) == PORT_REMOTE_CTL_NONE);   /* SDL_SCANCODE_A */
}

static void a_tap_lasts_two_slow_ticks(void)
{
    // Arrange: a swipe's press and release in the same instant, on a
    // machine whose ticks are far apart (the simulator's are 400 ms)
    PortRemoteKeys keys;
    memset(&keys, 0, sizeof(keys));
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_SELECT);
    portRemoteKeysRelease(&keys, PORT_REMOTE_CTL_SELECT);

    // Act / Assert: the first tick may have read the controller before the
    // press was polled; the second cannot have
    portRemoteKeysSettle(&keys, 400);
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_SELECT) == 1);
    portRemoteKeysSettle(&keys, 400);
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_SELECT) == 0);
}

static void a_tap_lasts_the_minimum_time_at_full_speed(void)
{
    // Arrange: ticks 16 ms apart
    PortRemoteKeys keys;
    int tick;
    memset(&keys, 0, sizeof(keys));
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_RIGHT);
    portRemoteKeysRelease(&keys, PORT_REMOTE_CTL_RIGHT);

    // Act / Assert: down for PORT_REMOTE_MIN_HOLD_MS, not two ticks
    for (tick = 0; tick < 6; tick++)
    {
        portRemoteKeysSettle(&keys, 16);
    }
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_RIGHT) == 1);   /* 96 ms */
    portRemoteKeysSettle(&keys, 16);
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_RIGHT) == 0);   /* 112 ms */
}

static void a_held_key_stays_down_until_released(void)
{
    // Arrange
    PortRemoteKeys keys;
    int tick;
    memset(&keys, 0, sizeof(keys));
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_MENU);
    for (tick = 0; tick < 10; tick++)
    {
        portRemoteKeysSettle(&keys, 400);
    }

    // Act / Assert
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_MENU) == 1);
    portRemoteKeysRelease(&keys, PORT_REMOTE_CTL_MENU);
    CHECK(portRemoteKeysLevel(&keys, PORT_REMOTE_CTL_MENU) == 0);
}

static void arrows_push_the_touch_surface(void)
{
    // Arrange
    PortRemoteKeys keys;
    int x = 1;
    int y = 1;
    memset(&keys, 0, sizeof(keys));
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_UP);
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_LEFT);
    portRemoteKeysPress(&keys, PORT_REMOTE_CTL_RIGHT);

    // Act
    portRemoteKeysAxes(&keys, &x, &y);

    // Assert: up is SDL's negative y; left and right together cancel
    CHECK(y == -32767);
    CHECK(x == 0);
}

static void remote_prompts_name_its_controls(void)
{
    // Act / Assert: the remote has no A, and no tvOS player has a Delete key
    CHECK(strcmp(portRemoteAcceptPrompt(1), "Press Select\n") == 0);
    CHECK(strcmp(portRemoteAcceptPrompt(0), "Press A\n") == 0);
    CHECK(strcmp(portRemoteUnbindHint(1), "Hold Unbinds, Menu Cancels\n") == 0);
    CHECK(strcmp(portRemoteUnbindHint(0), "Hold to Unbind\n") == 0);
}

static void tvos_bind_help_names_no_key(void)
{
    // Act
    const char *bind = portRemoteHelpFor("@bind");

    // Assert: on tvOS no player has a keyboard, so the bind rows' help
    // speaks of buttons and holding, and other rows keep their own line
    CHECK(bind != NULL);
    CHECK(strcmp(bind, "Press, then a button to add. Hold a button to unbind.") == 0);
    CHECK(portRemoteHelpFor("@bind_mode") == NULL);
    CHECK(portRemoteHelpFor(NULL) == NULL);
}

static void tvos_about_help_names_no_links(void)
{
    // Act
    const char *about = portRemoteHelpFor("@about");

    // Assert: tvOS opens no links, so About promises none
    CHECK(about != NULL);
    CHECK(strcmp(about, "Build version, commit and timestamp.") == 0);
}

static void tvos_skip_prompt_names_play_pause(void)
{
    // Act
    const char *remote = portRemoteSkipPrompt(1);
    const char *pad = portRemoteSkipPrompt(0);

    // Assert: the remote's Start is Play/Pause; a controller keeps Start
    CHECK(strcmp(remote, "Press Play/Pause to Skip\n") == 0);
    CHECK(strcmp(pad, "Press Start to Skip\n") == 0);
}

static void tvos_box_steps_on_a_fresh_push(void)
{
    // Arrange: a two-answer box, Yes = 0 and No = 1; stick dirs 1 right,
    // 2 left, 3 down, 4 up, 0 rest

    // Act / Assert: a fresh push left or right steps once, within the answers
    CHECK(portRemoteDlgStep(1, 2, 2, 0) == 0);
    CHECK(portRemoteDlgStep(0, 2, 1, 0) == 1);
    CHECK(portRemoteDlgStep(0, 2, 2, 0) == 0);
    CHECK(portRemoteDlgStep(1, 2, 1, 0) == 1);

    // Assert: a push still held does not step again, nor do up and down
    CHECK(portRemoteDlgStep(0, 2, 2, 2) == 0);
    CHECK(portRemoteDlgStep(1, 2, 2, 2) == 1);
    CHECK(portRemoteDlgStep(1, 2, 3, 0) == 1);
    CHECK(portRemoteDlgStep(1, 2, 4, 0) == 1);
    CHECK(portRemoteDlgStep(1, 2, 0, 2) == 1);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    readRemoteLine(argv[1]);
    no_shipped_layout_binds_classic_mode(argv[1]);
    standard_layouts_bind_achievement_challenges(argv[1]);
    remote_term_matches_the_remote_only();
    the_line_carries_the_remote_term();
    play_pause_is_start();
    menu_is_menu_back();
    select_is_menu_accept();
    the_touch_surface_is_the_stick();
    the_ring_is_the_c_buttons();
    the_ring_moves_the_menu_pointer();
    remote_names_its_controls();
    remote_names_its_ring();
    a_controller_arriving_takes_player_1_from_the_remote();
    a_second_controller_takes_player_2_from_the_remote();
    the_remote_arriving_takes_nothing();
    a_controller_already_ahead_of_the_remote_stays();
    an_empty_player_1_goes_to_a_controller_before_the_remote();
    remote_menu_cancels_capture();
    remote_keys_map_to_the_remote();
    a_tap_lasts_two_slow_ticks();
    a_tap_lasts_the_minimum_time_at_full_speed();
    a_held_key_stays_down_until_released();
    arrows_push_the_touch_surface();
    remote_prompts_name_its_controls();
    tvos_bind_help_names_no_key();
    tvos_about_help_names_no_links();
    tvos_skip_prompt_names_play_pause();
    tvos_box_steps_on_a_fresh_push();
    puts("test_remote_layout: PASS");
    return 0;
}
