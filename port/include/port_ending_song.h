#ifndef PORT_ENDING_SONG_H
#define PORT_ENDING_SONG_H
#include <ultra64.h>

/**
 * A mission's ending song, heard to its end (FORK-104).
 *
 * A mission's ending script starts its song on music track two, waits on a
 * timer of its own, fades to black and ends the level, which stops the music.
 * Runway's leaves 284 fields (4.73 s) for a plane theme whose last phrase
 * sounds for 5.1 s and then decays, so the theme lost its end, and the menu
 * music started 130 ms later where the console had its load to sit through.
 *
 * So the script's exit waits, on the screen it has already faded to black,
 * until the song has played the length the table in port_ending_song.c
 * gives it. It never waits longer than PORT_ENDING_SONG_MAX_HOLD, and a song
 * further than that from its end is left as the script cut it. A button
 * press skips an ending as before: that exit (bondview2.c) does not ask.
 * Demos and multiplayer never wait.
 */

/* The longest an exit waits, in 60 Hz fields. */
#define PORT_ENDING_SONG_MAX_HOLD 120

/* Fields the exit still waits for TRACK, which has played PLAYED fields,
 * after waiting HELD already; 0 is leave now. Pure. */
s32 portEndingSongWait(s32 track, s32 played, s32 held);

/* music.c: track two started playing TRACK. */
void portEndingSongStarted(s32 track);

/* chrai.c's AI_EndLevel: 1 while the exit should ask again on a later pass. */
s32 portEndingSongHoldsExit(void);

#endif
