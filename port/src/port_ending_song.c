/**
 * A mission's ending song, heard to its end (FORK-104). port_ending_song.h
 * has the behaviour; this file has the songs' lengths and the wait.
 */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "game/lv.h"
#include "game/mp_music.h"
#include "game/player.h"
#include "port_ending_song.h"

struct EndingSong
{
    s32 track;
    s32 fields; /* 60 Hz fields from its start to where it has died away */
};

/* Measured from an offline render of the track alone:
 * GE_MUSIC_EXPORT=<track number> GE_MUSIC_EXPORT_SECONDS=30. The length is
 * where the last phrase's decay is about 24 dB under the phrase.
 *
 * M_RUNWAYPLANE: full level until 5.10 s, 5.50 s at -19 dB, 5.75 s at
 * -24 dB. */
static const struct EndingSong sEndingSongs[] = {
    { M_RUNWAYPLANE, 340 },
};

static s32 sTrack;          /* what track two last started */
static s32 sStartField;     /* g_GlobalTimer then */
static s32 sHoldField = -1; /* g_GlobalTimer when the exit first waited */

s32 portEndingSongWait(s32 track, s32 played, s32 held)
{
    u32 i;

    for (i = 0; i < sizeof(sEndingSongs) / sizeof(sEndingSongs[0]); i++)
    {
        s32 left;

        if (sEndingSongs[i].track != track)
        {
            continue;
        }
        left = sEndingSongs[i].fields - played;
        if (left <= 0 || played < 0 || held < 0 || held + left > PORT_ENDING_SONG_MAX_HOLD)
        {
            return 0;
        }
        return left;
    }
    return 0;
}

extern s32 g_musicXTrack2CurrentTrackNum; /* music.c */
extern s32 get_is_ramrom_flag(void);      /* a demo is playing */

void portEndingSongStarted(s32 track)
{
    sTrack = track;
    sStartField = g_GlobalTimer;
    sHoldField = -1;
}

s32 portEndingSongHoldsExit(void)
{
    MISSION_STATE_ID state = get_mission_state();
    s32 left;

    /* Only a song still playing as the level's own track two. */
    if (get_is_ramrom_flag() || getPlayerCount() != 1
        || (state != MISSION_STATE_2 && state != MISSION_STATE_5)
        || sTrack == 0 || g_musicXTrack2CurrentTrackNum != sTrack)
    {
        return 0;
    }
    if (sHoldField < 0)
    {
        sHoldField = g_GlobalTimer;
    }
    left = portEndingSongWait(sTrack, g_GlobalTimer - sStartField, g_GlobalTimer - sHoldField);
    if (left > 0 && sHoldField == g_GlobalTimer && getenv("GE_SNDDBG") != NULL)
    {
        fprintf(stderr, "ge: music: level exit waits %d fields for track %d\n", left, sTrack);
    }
    return left > 0;
}
