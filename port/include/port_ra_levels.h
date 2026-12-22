/* RetroAchievements: the mission and the difficulty an achievement is for,
 * read from its description (FORK-136, RA-003).
 *
 * rcheevos says a challenge is under way while every condition but the ones
 * that earn the achievement holds. The real set has an achievement whose
 * level is asked only by those last conditions, so its challenge is under
 * way in every mission. Nearly every description of the set names its
 * mission in the game's own words ("Depot", "Surface II"), so a challenge is
 * shown only in a mission its description names, and, when it names a
 * difficulty too ("on 00 Agent"), only at that difficulty.
 * This decides what is drawn and nothing else: an achievement is earned
 * wherever the set says it is.
 *
 * Pure: the names here are the game's, and nothing is read from the set but
 * the description rcheevos gives at run time. */
#ifndef PORT_RA_LEVELS_H
#define PORT_RA_LEVELS_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PORT_RA_LEVEL_DAM,
    PORT_RA_LEVEL_FACILITY,
    PORT_RA_LEVEL_RUNWAY,
    PORT_RA_LEVEL_SURFACE1,
    PORT_RA_LEVEL_BUNKER1,
    PORT_RA_LEVEL_SILO,
    PORT_RA_LEVEL_FRIGATE,
    PORT_RA_LEVEL_SURFACE2,
    PORT_RA_LEVEL_BUNKER2,
    PORT_RA_LEVEL_STATUE,
    PORT_RA_LEVEL_ARCHIVES,
    PORT_RA_LEVEL_STREETS,
    PORT_RA_LEVEL_DEPOT,
    PORT_RA_LEVEL_TRAIN,
    PORT_RA_LEVEL_JUNGLE,
    PORT_RA_LEVEL_CONTROL,
    PORT_RA_LEVEL_CAVERNS,
    PORT_RA_LEVEL_CRADLE,
    PORT_RA_LEVEL_AZTEC,
    PORT_RA_LEVEL_EGYPTIAN,
    PORT_RA_LEVELS
};

/* The missions text names, a bit for each (1u << PORT_RA_LEVEL_...); 0 when
 * it names none. A name is a whole word with its capital, as the game writes
 * it. "Surface" and "Bunker" name both of their missions unless I, II, 1 or
 * 2 follows. */
unsigned portRaLevelsNamed(const char *maybe_text);

/* A mission's name for a list ("Dam", "Surface 1"); "" for no mission. */
const char *portRaLevelName(int level);

/* 1 when a challenge whose description names `named` is shown in mission
 * level (PORT_RA_LEVEL_..., or -1 outside a mission and in one of no solo
 * mission): one that names no mission is shown everywhere, and one that
 * names some only in those. */
int portRaLevelShows(unsigned named, int level);

/* The game's difficulties, in its own order. */
enum {
    PORT_RA_DIFFICULTY_AGENT,
    PORT_RA_DIFFICULTY_SECRET_AGENT,
    PORT_RA_DIFFICULTY_00_AGENT,
    PORT_RA_DIFFICULTY_007
};

/* The difficulty text names (PORT_RA_DIFFICULTY_...), or -1 when it names
 * none: "00 Agent", "Secret Agent", "007", or "Agent" alone, each a whole
 * word as the game writes it. The easiest, when it names several. */
int portRaDifficultyNamed(const char *maybe_text);

/* 1 when a challenge whose description names difficulty `named` is shown at
 * difficulty (PORT_RA_DIFFICULTY_..., or -1 outside a mission): one that
 * names none is shown at any, and one that names one only at that one. The
 * set earns an achievement at the difficulty its description names and at
 * no harder one (the owner's play, 2026-12-21: Runway on Secret Agent
 * earned Secret Agent's achievement and not Agent's). */
int portRaDifficultyShows(int named, int difficulty);

/* Both together: where a description says its challenge belongs. */
typedef struct PortRaWhere {
    unsigned levels; /* portRaLevelsNamed's */
    int difficulty;  /* portRaDifficultyNamed's */
} PortRaWhere;

PortRaWhere portRaWhereNamed(const char *maybe_text);
int portRaWhereShows(PortRaWhere named, int level, int difficulty);

#ifdef __cplusplus
}
#endif

#endif
