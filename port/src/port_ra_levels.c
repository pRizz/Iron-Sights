/* RetroAchievements: the mission and the difficulty a description names
 * (port_ra_levels.h, FORK-136, RA-003). Pure. */
#include <stddef.h>
#include <string.h>

#include "port_ra_levels.h"

/* 1 when text begins with prefix. The game's include/string.h, which this
 * file is compiled with, declares no strncmp. */
static int startsWith(const char *text, const char *prefix)
{
    while (*prefix != '\0') {
        if (*text++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

/* A mission's name as the game writes it, and the missions it stands for:
 * two for the names two missions share. */
static const struct {
    const char *name;
    unsigned levels;
    int numbered; /* 1 when I, II, 1 or 2 after it picks one of the two */
} sNames[] = {
    { "Dam", 1u << PORT_RA_LEVEL_DAM, 0 },
    { "Facility", 1u << PORT_RA_LEVEL_FACILITY, 0 },
    { "Runway", 1u << PORT_RA_LEVEL_RUNWAY, 0 },
    { "Surface", (1u << PORT_RA_LEVEL_SURFACE1) | (1u << PORT_RA_LEVEL_SURFACE2), 1 },
    { "Bunker", (1u << PORT_RA_LEVEL_BUNKER1) | (1u << PORT_RA_LEVEL_BUNKER2), 1 },
    { "Silo", 1u << PORT_RA_LEVEL_SILO, 0 },
    { "Frigate", 1u << PORT_RA_LEVEL_FRIGATE, 0 },
    { "Statue", 1u << PORT_RA_LEVEL_STATUE, 0 },
    { "Archives", 1u << PORT_RA_LEVEL_ARCHIVES, 0 },
    { "Streets", 1u << PORT_RA_LEVEL_STREETS, 0 },
    { "Depot", 1u << PORT_RA_LEVEL_DEPOT, 0 },
    { "Train", 1u << PORT_RA_LEVEL_TRAIN, 0 },
    { "Jungle", 1u << PORT_RA_LEVEL_JUNGLE, 0 },
    { "Control", 1u << PORT_RA_LEVEL_CONTROL, 0 },
    { "Caverns", 1u << PORT_RA_LEVEL_CAVERNS, 0 },
    { "Cradle", 1u << PORT_RA_LEVEL_CRADLE, 0 },
    { "Aztec", 1u << PORT_RA_LEVEL_AZTEC, 0 },
    { "Egyptian", 1u << PORT_RA_LEVEL_EGYPTIAN, 0 },
};

static int wordCharacter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

/* Which of a shared name's two missions the word after it picks: 1, 2, or 0
 * for neither. after points just past the name. */
static int numberAfter(const char *after)
{
    static const struct {
        const char *word;
        int which;
    } numbers[] = { { " II", 2 }, { " I", 1 }, { " 2", 2 }, { " 1", 1 } };
    size_t i;

    for (i = 0; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
        const size_t length = strlen(numbers[i].word);

        if (startsWith(after, numbers[i].word) && !wordCharacter(after[length])) {
            return numbers[i].which;
        }
    }
    return 0;
}

unsigned portRaLevelsNamed(const char *maybe_text)
{
    const char *at;
    unsigned named = 0;

    if (maybe_text == NULL) {
        return 0;
    }
    for (at = maybe_text; *at != '\0'; at++) {
        size_t i;

        if (at != maybe_text && wordCharacter(at[-1])) {
            continue; /* not a word's start */
        }
        for (i = 0; i < sizeof(sNames) / sizeof(sNames[0]); i++) {
            const size_t length = strlen(sNames[i].name);
            int which;

            if (!startsWith(at, sNames[i].name) || wordCharacter(at[length])) {
                continue;
            }
            which = sNames[i].numbered ? numberAfter(at + length) : 0;
            if (which == 1) {
                named |= sNames[i].levels & ((1u << PORT_RA_LEVEL_SURFACE1) | (1u << PORT_RA_LEVEL_BUNKER1));
            } else if (which == 2) {
                named |= sNames[i].levels & ((1u << PORT_RA_LEVEL_SURFACE2) | (1u << PORT_RA_LEVEL_BUNKER2));
            } else {
                named |= sNames[i].levels;
            }
        }
    }
    return named;
}

const char *portRaLevelName(int level)
{
    static const char *const names[PORT_RA_LEVELS] = {
        "Dam",    "Facility", "Runway",   "Surface 1", "Bunker 1", "Silo",   "Frigate", "Surface 2", "Bunker 2", "Statue",
        "Archives", "Streets", "Depot",   "Train",     "Jungle",   "Control", "Caverns", "Cradle",    "Aztec",    "Egyptian",
    };

    return (level >= 0 && level < PORT_RA_LEVELS) ? names[level] : "";
}

int portRaLevelShows(unsigned named, int level)
{
    if (named == 0) {
        return 1;
    }
    return level >= 0 && level < PORT_RA_LEVELS && (named & (1u << level)) != 0;
}

/* 1 when word starts at `at` as a whole word. */
static int wordAt(const char *text, const char *at, const char *word)
{
    const size_t length = strlen(word);

    return (at == text || !wordCharacter(at[-1])) && startsWith(at, word) && !wordCharacter(at[length]);
}

int portRaDifficultyNamed(const char *maybe_text)
{
    /* the longer names first: "00 Agent" and "Secret Agent" end in "Agent" */
    static const struct {
        const char *name;
        int difficulty;
    } names[] = {
        { "00 Agent", PORT_RA_DIFFICULTY_00_AGENT },
        { "Secret Agent", PORT_RA_DIFFICULTY_SECRET_AGENT },
        { "007", PORT_RA_DIFFICULTY_007 },
        { "Agent", PORT_RA_DIFFICULTY_AGENT },
    };
    const char *at;
    int named = -1;

    if (maybe_text == NULL) {
        return -1;
    }
    for (at = maybe_text; *at != '\0'; at++) {
        size_t i;

        for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
            if (wordAt(maybe_text, at, names[i].name)) {
                if (named < 0 || names[i].difficulty < named) {
                    named = names[i].difficulty;
                }
                at += strlen(names[i].name) - 1; /* past it: its "Agent" is not another name */
                break;
            }
        }
    }
    return named;
}

int portRaDifficultyShows(int named, int difficulty)
{
    return named < 0 || difficulty == named;
}

PortRaWhere portRaWhereNamed(const char *maybe_text)
{
    PortRaWhere where;

    where.levels = portRaLevelsNamed(maybe_text);
    where.difficulty = portRaDifficultyNamed(maybe_text);
    return where;
}

int portRaWhereShows(PortRaWhere named, int level, int difficulty)
{
    return portRaLevelShows(named.levels, level) && portRaDifficultyShows(named.difficulty, difficulty);
}
