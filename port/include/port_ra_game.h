/* RetroAchievements: what play asks of the game (FORK-136, RA-003).
 * port_ra_game.c gives these; a ROM-free harness stands in for them, so
 * port_ra_play.c compiles without the game's headers. Plain C types only. */
#ifndef PORT_RA_GAME_H
#define PORT_RA_GAME_H

#include "port_ra_fairplay.h"
#include "port_ra_toast.h"

/* The fair-play settings as the game holds them now. */
void portRaGameFairInput(PortRaFairInput *out);
/* The host's clock in microseconds. */
unsigned long long portRaGameMicros(void);
/* The mission being played, or -1 in the menus: a change is a level load. */
int portRaGameStage(void);
/* The same as port_ra_levels.h numbers the solo missions (PORT_RA_LEVEL_...),
 * or -1 in the menus and in a level that is none of them. */
int portRaGameLevel(void);
/* The mission's difficulty (PORT_RA_DIFFICULTY_..., the game's own
 * numbers), or -1 in a multiplayer game. */
int portRaGameDifficulty(void);
/* 1 once the mission's play has begun: its load and its opening shot (the
 * overview camera and the swirl to Bond's eyes) are over and the view is
 * the player's. 0 until then, and in the menus. A challenge that is lost
 * before this was not lost by the player (port_ra_play.c). */
int portRaGamePlaying(void);
/* 1 once for each press of the Achievement Challenges control (the key and
 * the controller button bound to it), which opens the challenges under way
 * into cards and closes them. */
int portRaGameChallengesPressed(void);
/* Plays the sound of a pop-up of this kind (PORT_RA_TOAST_...). */
void portRaGameSound(int toast_kind);
/* The console's `ra sound`: how many sounds the ROM has, and one of them
 * played by its number (the unlock's for a number below 0) after stopping
 * the one played before. Returns 0 when there is no such sound or no sound
 * is loaded. */
int portRaGameSoundCount(void);
int portRaGameSoundPreview(int number);
/* The console's `ra music`: how many music tracks the ROM has, track 0
 * being none, and one of them played. A track short enough for the game's
 * small music player (the watch's and the alarm's) plays there, over the
 * level's music, as a cue for an unlock would (PORT_RA_MUSIC_OVER); a
 * longer one takes the main player and replaces what was playing
 * (PORT_RA_MUSIC_INSTEAD). 0 stops what the preview started. Returns
 * PORT_RA_MUSIC_NONE when there is no such track or no sound is loaded. */
enum { PORT_RA_MUSIC_NONE, PORT_RA_MUSIC_OVER, PORT_RA_MUSIC_INSTEAD };
int portRaGameMusicCount(void);
int portRaGameMusicPreview(int number);

/* port_ra_play.c's, for the game's draw hook: what to draw at now_ms, as
 * portRaToastView gives it, with the sound of a pop-up that comes up on
 * this call. */
void portRaPlayView(unsigned now_ms, PortRaToastView *out);

#endif
