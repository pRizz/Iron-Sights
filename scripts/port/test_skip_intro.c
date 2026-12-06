/* Included by test_noclip.c: Skip Intro (FORK-121) is off by default, is a
 * toggle row, and changes only the launch's legal screen: with it on that
 * screen leaves for the file select at its time, or at a press once it has
 * been drawn. */
#include "../../port/src/port_skip_intro.c"

static void testSkipIntro(void)
{
    s32 setting = -1;
    const s32 row = portOptFind("skip_intro");

    /* Arrange: the default, as a new midas.ini has it. */
    assert(portJoyPortOptionGet("skip_intro", &setting) && setting == PORT_SKIP_INTRO_DEFAULT && setting == 0);
    assert(row >= 0 && portOptIsToggle(row));

    /* Off: the legal screen is Rare's, whatever happens on it. */
    portSkipIntroLegalDrawn();
    assert(!portSkipIntroLeavesLegal(TRUE, TRUE, FALSE));
    assert(!portSkipIntroLeavesLegal(TRUE, FALSE, TRUE));
    skipIntroLegalDrawn = FALSE;

    /* On, the launch's pass: its four seconds end it, and so does a press,
     * but only once the screen has been drawn (the updater's proof of a
     * started build, port_update.h). */
    assert(portJoyPortOptionSet("skip_intro", 1));
    assert(portJoyPortOptionGet("skip_intro", &setting) && setting == 1);
    assert(!portSkipIntroLeavesLegal(TRUE, FALSE, FALSE));
    assert(!portSkipIntroLeavesLegal(TRUE, FALSE, TRUE));
    assert(portSkipIntroLeavesLegal(TRUE, TRUE, FALSE));
    portSkipIntroLegalDrawn();
    assert(!portSkipIntroLeavesLegal(TRUE, FALSE, FALSE));
    assert(portSkipIntroLeavesLegal(TRUE, FALSE, TRUE));
    assert(portSkipIntroLeavesLegal(TRUE, TRUE, TRUE));

    /* On, a later pass (the idle loop from the file select): untouched. */
    assert(!portSkipIntroLeavesLegal(FALSE, TRUE, FALSE));
    assert(!portSkipIntroLeavesLegal(FALSE, FALSE, TRUE));

    /* Any non-zero value is on; the default puts it back. */
    assert(portJoyPortOptionSet("skip_intro", 7));
    assert(portJoyPortOptionGet("skip_intro", &setting) && setting == 1);
    assert(portJoyPortOptionSet("skip_intro", PORT_SKIP_INTRO_DEFAULT));
    assert(!portSkipIntroLeavesLegal(TRUE, TRUE, TRUE));
    skipIntroLegalDrawn = FALSE;
}
