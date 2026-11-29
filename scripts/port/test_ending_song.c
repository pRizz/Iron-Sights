/* ROM-free checks of the ending song's wait (FORK-104, port_ending_song.h). */
#include <assert.h>
#include <stdarg.h>
#include "../../port/src/port_ending_song.c"

/* The game's assert reports through this. */
void osSyncPrintf(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    abort();
}

/* What the game would answer. */
s32 g_GlobalTimer;
s32 g_musicXTrack2CurrentTrackNum;
static MISSION_STATE_ID state = MISSION_STATE_2;
static s32 demo, players = 1;

MISSION_STATE_ID get_mission_state(void) { return state; }
s32 get_is_ramrom_flag(void) { return demo; }
s32 getPlayerCount(void) { return players; }

enum { SONG = 340, SCRIPT = 284 }; /* the plane theme; where Runway's script leaves it */

static void play(s32 track, s32 at)
{
    g_GlobalTimer = at;
    g_musicXTrack2CurrentTrackNum = track;
    portEndingSongStarted(track);
}

static void testWait(void)
{
    /* Runway's script exits 284 fields in: 56 more finish the theme. */
    assert(portEndingSongWait(M_RUNWAYPLANE, SCRIPT, 0) == SONG - SCRIPT);
    assert(portEndingSongWait(M_RUNWAYPLANE, SONG - 1, 55) == 1);
    assert(portEndingSongWait(M_RUNWAYPLANE, SONG, 56) == 0);
    assert(portEndingSongWait(M_RUNWAYPLANE, SONG + 500, 0) == 0);
    /* A song further from its end than the longest wait is left as cut. */
    assert(portEndingSongWait(M_RUNWAYPLANE, SONG - PORT_ENDING_SONG_MAX_HOLD, 0) == PORT_ENDING_SONG_MAX_HOLD);
    assert(portEndingSongWait(M_RUNWAYPLANE, SONG - PORT_ENDING_SONG_MAX_HOLD - 1, 0) == 0);
    /* Nor does a wait run past it, whatever the song's clock says. */
    assert(portEndingSongWait(M_RUNWAYPLANE, SCRIPT, PORT_ENDING_SONG_MAX_HOLD) == 0);
    assert(portEndingSongWait(M_RUNWAYPLANE, -1, 0) == 0);
    assert(portEndingSongWait(M_RUNWAYPLANE, SCRIPT, -1) == 0);
    /* A looping mission theme has no end to wait for. */
    assert(portEndingSongWait(M_RUNWAYX, SCRIPT, 0) == 0);
    assert(portEndingSongWait(M_NONE, SCRIPT, 0) == 0);
}

static void testExit(void)
{
    s32 field;

    /* The script's exit waits from field 284 of the song to its end. */
    play(M_RUNWAYPLANE, 1000);
    for (field = SCRIPT; field < SONG; field++)
    {
        g_GlobalTimer = 1000 + field;
        assert(portEndingSongHoldsExit() == 1);
    }
    g_GlobalTimer = 1000 + SONG;
    assert(portEndingSongHoldsExit() == 0);

    /* An exit after the song's end leaves at once. */
    play(M_RUNWAYPLANE, 0);
    g_GlobalTimer = SONG + 60;
    assert(portEndingSongHoldsExit() == 0);

    /* So does one too far from it. */
    play(M_RUNWAYPLANE, 0);
    g_GlobalTimer = 100;
    assert(portEndingSongHoldsExit() == 0);

    /* Not a demo, not multiplayer, not once the level's music is back. */
    play(M_RUNWAYPLANE, 0);
    g_GlobalTimer = SCRIPT;
    demo = 1;
    assert(portEndingSongHoldsExit() == 0);
    demo = 0;
    players = 2;
    assert(portEndingSongHoldsExit() == 0);
    players = 1;
    state = MISSION_STATE_1;
    assert(portEndingSongHoldsExit() == 0);
    state = MISSION_STATE_5;
    assert(portEndingSongHoldsExit() == 1);
    state = MISSION_STATE_2;

    /* Not when track two has stopped or plays something else. */
    g_musicXTrack2CurrentTrackNum = 0;
    assert(portEndingSongHoldsExit() == 0);
    g_musicXTrack2CurrentTrackNum = M_RUNWAYX;
    assert(portEndingSongHoldsExit() == 0);
    play(M_RUNWAYX, 0);
    g_GlobalTimer = SCRIPT;
    assert(portEndingSongHoldsExit() == 0);

    /* A song started again counts, and waits, from its new start. */
    play(M_RUNWAYPLANE, 5000);
    g_GlobalTimer = 5000 + SCRIPT;
    assert(portEndingSongHoldsExit() == 1);
    play(M_RUNWAYPLANE, 6000);
    g_GlobalTimer = 6000 + SONG - 1;
    assert(portEndingSongHoldsExit() == 1);
    g_GlobalTimer = 6000 + SONG;
    assert(portEndingSongHoldsExit() == 0);
}

int main(void)
{
    testWait();
    testExit();
    return 0;
}
