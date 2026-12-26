/* RetroAchievements: the mission and the difficulty an achievement is for,
 * read from its description and, for the two Surface and the two Bunker
 * missions, its title (FORK-136; port_ra_levels.c). Part of
 * test_ra_play.sh. The sentences here are made up in the forms the set
 * uses; none is the set's. */
#include <stdio.h>
#include <stdlib.h>

#include "port_ra_levels.h"

void testRaLevels(void);

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

/* A description that names no mission and no difficulty. */
static const PortRaWhere sAnywhere = { 0, -1 };

/* A description names its mission in the game's own words. */
static void caseLevels(void)
{
    const unsigned depot = 1u << PORT_RA_LEVEL_DEPOT;
    const unsigned surfaces = (1u << PORT_RA_LEVEL_SURFACE1) | (1u << PORT_RA_LEVEL_SURFACE2);

    const unsigned surface1 = 1u << PORT_RA_LEVEL_SURFACE1, surface2 = 1u << PORT_RA_LEVEL_SURFACE2;
    const unsigned bunker1 = 1u << PORT_RA_LEVEL_BUNKER1, bunker2 = 1u << PORT_RA_LEVEL_BUNKER2;

    CHECK(portRaLevelsNamed(NULL, NULL) == 0 && portRaLevelsNamed("", "") == 0);
    CHECK(portRaLevelsNamed("Finish Depot on 00 Agent in under two minutes", NULL) == depot);
    CHECK(portRaLevelsNamed("Depot: no one is hurt", NULL) == depot && portRaLevelsNamed("Complete the Depot.", NULL) == depot);
    CHECK(portRaLevelsNamed("Beat the target time", NULL) == 0);
    /* a whole word with its capital, never a part of one or the plain word */
    CHECK(portRaLevelsNamed("Damage no one", NULL) == 0 && portRaLevelsNamed("Take control of the train", NULL) == 0);
    CHECK(portRaLevelsNamed("Trains and Dams", NULL) == 0);
    CHECK(portRaLevelsNamed("In Dam, open the gate", NULL) == 1u << PORT_RA_LEVEL_DAM);
    CHECK(portRaLevelsNamed("Egyptian and Aztec", NULL) == ((1u << PORT_RA_LEVEL_EGYPTIAN) | (1u << PORT_RA_LEVEL_AZTEC)));

    /* the names two missions share: a number after the name picks one */
    CHECK(portRaLevelsNamed("Complete Surface I on Agent", NULL) == surface1);
    CHECK(portRaLevelsNamed("Complete Surface II on Agent", NULL) == surface2);
    CHECK(portRaLevelsNamed("Complete Surface 2.", NULL) == surface2 && portRaLevelsNamed("Bunker 1", NULL) == bunker1);
    CHECK(portRaLevelsNamed("Bunker II, quietly", NULL) == bunker2);
    /* or an ordinal before it, a whole word */
    CHECK(portRaLevelsNamed("Complete the second Bunker mission on Agent", NULL) == bunker2);
    CHECK(portRaLevelsNamed("Complete the second Surface mission on 00 Agent", NULL) == surface2);
    CHECK(portRaLevelsNamed("Second Bunker mission, quietly", NULL) == bunker2);
    CHECK(portRaLevelsNamed("2nd Surface", NULL) == surface2);
    CHECK(portRaLevelsNamed("The first Bunker mission", NULL) == bunker1);
    CHECK(portRaLevelsNamed("In the 1st Surface", NULL) == surface1);
    CHECK(portRaLevelsNamed("A nanosecond Bunker run", NULL) == bunker1); /* part of a word is no ordinal */
    CHECK(portRaLevelsNamed("second", NULL) == 0 && portRaLevelsNamed("The second Dam run", NULL) == 1u << PORT_RA_LEVEL_DAM);
    /* the name alone is the first of the two, as the set writes it */
    CHECK(portRaLevelsNamed("Complete Surface on Agent", NULL) == surface1 && portRaLevelsNamed("Bunker", NULL) == bunker1);
    CHECK(portRaLevelsNamed("Complete the Bunker mission on Agent", NULL) == bunker1);
    CHECK(portRaLevelsNamed("Bunker - hurt no scientist", NULL) == bunker1);
    CHECK(portRaLevelsNamed("Bunker In a hurry", NULL) == bunker1); /* "In" is no number */
    CHECK(portRaLevelsNamed("Surface and Bunker in one sitting", NULL) == (surface1 | bunker1));
    /* unless the title numbers it: the title is asked only when the description gives the name alone */
    CHECK(portRaLevelsNamed("Complete the Bunker mission on Agent", "Severnaya Bunker II [A]") == bunker2);
    CHECK(portRaLevelsNamed("Complete the Surface mission", "Severnaya Surface II - In The Dark") == surface2);
    CHECK(portRaLevelsNamed("Complete the Bunker mission on Agent", "Severnaya Bunker [A]") == bunker1);
    CHECK(portRaLevelsNamed("Complete the Bunker mission on Agent", "Agent 41 - Bunker I") == bunker1);
    CHECK(portRaLevelsNamed("Complete the Bunker mission", "Surface II") == bunker1); /* the other name's number */
    CHECK(portRaLevelsNamed("Complete the second Bunker mission", "Severnaya Bunker I") == bunker2); /* the description's own */
    CHECK(portRaLevelsNamed("Bunker II - back in the Bunker", "Bunker I") == bunker2); /* numbered once in the description */
    CHECK(portRaLevelsNamed("Surface, then Bunker II", "Surface II and Bunker I") == (surface2 | bunker2));
    /* and the title names nothing by itself */
    CHECK(portRaLevelsNamed("Hurt no one", "Bunker II") == 0 && portRaLevelsNamed(NULL, "Dam") == 0);
    CHECK(portRaLevelsNamed("Finish Dam on Agent", "Bunker II") == 1u << PORT_RA_LEVEL_DAM);
    CHECK(portRaWhereNamed("Complete the Bunker mission on 00 Agent", "Severnaya Bunker II [00]").levels == bunker2);
    /* a title names no difficulty */
    CHECK(portRaWhereNamed("Complete the Bunker mission", "007 in the Bunker II").difficulty == -1);

    /* one that names none is shown everywhere; one that names some, only there */
    CHECK(portRaLevelShows(0, -1) && portRaLevelShows(0, PORT_RA_LEVEL_DAM));
    CHECK(portRaLevelShows(depot, PORT_RA_LEVEL_DEPOT) && !portRaLevelShows(depot, PORT_RA_LEVEL_DAM));
    CHECK(!portRaLevelShows(depot, -1) && !portRaLevelShows(depot, PORT_RA_LEVELS));
    CHECK(portRaLevelShows(surfaces, PORT_RA_LEVEL_SURFACE2) && !portRaLevelShows(surfaces, PORT_RA_LEVEL_BUNKER2));
}

/* A description names its difficulty too, and a challenge is shown only at
 * that one. */
static void caseDifficulties(void)
{
    PortRaWhere where;

    CHECK(portRaDifficultyNamed(NULL) == -1 && portRaDifficultyNamed("Hurt no one in Depot") == -1);
    CHECK(portRaDifficultyNamed("Complete Dam on Agent") == PORT_RA_DIFFICULTY_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on Secret Agent") == PORT_RA_DIFFICULTY_SECRET_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on 00 Agent") == PORT_RA_DIFFICULTY_00_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on 007 with no health") == PORT_RA_DIFFICULTY_007);
    CHECK(portRaDifficultyNamed("00 Agent Depot - enter the train") == PORT_RA_DIFFICULTY_00_AGENT);
    /* whole words as the game writes them */
    CHECK(portRaDifficultyNamed("Be a secret agent") == -1 && portRaDifficultyNamed("Agents beware") == -1);
    CHECK(portRaDifficultyNamed("In 2007") == -1 && portRaDifficultyNamed("100 Agent") == PORT_RA_DIFFICULTY_AGENT);
    /* the easiest of several */
    CHECK(portRaDifficultyNamed("On 00 Agent or Secret Agent") == PORT_RA_DIFFICULTY_SECRET_AGENT);

    CHECK(portRaDifficultyShows(-1, -1) && portRaDifficultyShows(-1, PORT_RA_DIFFICULTY_007));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_SECRET_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_SECRET_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_007));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_007, PORT_RA_DIFFICULTY_007));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_007, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, -1)); /* outside a mission */

    /* both together */
    where = portRaWhereNamed("00 Agent Depot - enter the train", NULL);
    CHECK(where.levels == 1u << PORT_RA_LEVEL_DEPOT && where.difficulty == PORT_RA_DIFFICULTY_00_AGENT);
    CHECK(portRaWhereShows(where, PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaWhereShows(where, PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaWhereShows(where, PORT_RA_LEVEL_DAM, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(portRaWhereShows(sAnywhere, -1, -1));
}

void testRaLevels(void)
{
    caseLevels();
    caseDifficulties();
}
