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

/* A mission's name as the game writes it. Two names are shared by two
 * missions each: first is the one played first, second the other (-1 for a
 * name only one mission has). */
static const struct {
    const char *name;
    int first;
    int second;
} sNames[] = {
    { "Dam", PORT_RA_LEVEL_DAM, -1 },
    { "Facility", PORT_RA_LEVEL_FACILITY, -1 },
    { "Runway", PORT_RA_LEVEL_RUNWAY, -1 },
    { "Surface", PORT_RA_LEVEL_SURFACE1, PORT_RA_LEVEL_SURFACE2 },
    { "Bunker", PORT_RA_LEVEL_BUNKER1, PORT_RA_LEVEL_BUNKER2 },
    { "Silo", PORT_RA_LEVEL_SILO, -1 },
    { "Frigate", PORT_RA_LEVEL_FRIGATE, -1 },
    { "Statue", PORT_RA_LEVEL_STATUE, -1 },
    { "Archives", PORT_RA_LEVEL_ARCHIVES, -1 },
    { "Streets", PORT_RA_LEVEL_STREETS, -1 },
    { "Depot", PORT_RA_LEVEL_DEPOT, -1 },
    { "Train", PORT_RA_LEVEL_TRAIN, -1 },
    { "Jungle", PORT_RA_LEVEL_JUNGLE, -1 },
    { "Control", PORT_RA_LEVEL_CONTROL, -1 },
    { "Caverns", PORT_RA_LEVEL_CAVERNS, -1 },
    { "Cradle", PORT_RA_LEVEL_CRADLE, -1 },
    { "Aztec", PORT_RA_LEVEL_AZTEC, -1 },
    { "Egyptian", PORT_RA_LEVEL_EGYPTIAN, -1 },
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

/* Which of the two the word before the name picks ("the second Bunker
 * mission"): 1, 2, or 0 for neither. at points at the name, in text. */
static int ordinalBefore(const char *text, const char *at)
{
    static const struct {
        const char *word;
        int which;
    } ordinals[] = {
        { "second ", 2 }, { "Second ", 2 }, { "2nd ", 2 }, { "first ", 1 }, { "First ", 1 }, { "1st ", 1 },
    };
    const size_t before = (size_t) (at - text);
    size_t i;

    for (i = 0; i < sizeof(ordinals) / sizeof(ordinals[0]); i++) {
        const size_t length = strlen(ordinals[i].word);

        if (before >= length && startsWith(at - length, ordinals[i].word) &&
            (before == length || !wordCharacter((at - length)[-1]))) {
            return ordinals[i].which;
        }
    }
    return 0;
}

/* What one text says. */
typedef struct LevelsRead {
    unsigned named; /* the missions it names outright: a name one mission has, or a shared one with its number */
    unsigned open;  /* both missions of each shared name it gives no number */
} LevelsRead;

static LevelsRead levelsRead(const char *maybe_text)
{
    LevelsRead read = { 0, 0 };
    const char *at;

    if (maybe_text == NULL) {
        return read;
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
            if (sNames[i].second < 0) {
                read.named |= 1u << sNames[i].first;
                continue;
            }
            which = numberAfter(at + length);
            if (which == 0) {
                which = ordinalBefore(maybe_text, at);
            }
            if (which == 1) {
                read.named |= 1u << sNames[i].first;
            } else if (which == 2) {
                read.named |= 1u << sNames[i].second;
            } else {
                read.open |= (1u << sNames[i].first) | (1u << sNames[i].second);
            }
        }
    }
    return read;
}

unsigned portRaLevelsNamed(const char *maybe_description, const char *maybe_title)
{
    const LevelsRead said = levelsRead(maybe_description);
    unsigned named = said.named;
    LevelsRead title;
    size_t i;

    if (said.open == 0) {
        return named;
    }
    title = levelsRead(maybe_title);
    for (i = 0; i < sizeof(sNames) / sizeof(sNames[0]); i++) {
        unsigned pair;

        if (sNames[i].second < 0) {
            continue;
        }
        pair = (1u << sNames[i].first) | (1u << sNames[i].second);
        if ((said.open & pair) == 0 || (named & pair) != 0) {
            continue; /* not named, or the description numbers it elsewhere */
        }
        /* the title's number, or the first of the two: the set writes the
         * second with its number and the first often without */
        named |= (title.named & pair) != 0 ? (title.named & pair) : 1u << sNames[i].first;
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

PortRaWhere portRaWhereNamed(const char *maybe_description, const char *maybe_title)
{
    PortRaWhere where;

    where.levels = portRaLevelsNamed(maybe_description, maybe_title);
    where.difficulty = portRaDifficultyNamed(maybe_description);
    return where;
}

int portRaWhereShows(PortRaWhere named, int level, int difficulty)
{
    return portRaLevelShows(named.levels, level) && portRaDifficultyShows(named.difficulty, difficulty);
}
