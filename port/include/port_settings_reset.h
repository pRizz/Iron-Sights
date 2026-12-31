/* Reset Settings (FORK-103): put every setting, or one menu page's settings,
 * back to its default.
 *
 * A section is a menu page. Its keys are the settings that page shows in the
 * Options folder (src/game/front.c) and on the watch (port_watchpages.c);
 * scripts/port/settings_reset.py checks that each section's list agrees with
 * both menus. The defaults are the option table's own, captured from the code
 * before midas.ini is read (port_options.c portOptCaptureDefaults), so the
 * reset has no second copy of them. Binds, layouts, the window and the keys in
 * port_settings_reset.c's sResetNever (consent and hardware setup) are never
 * reset. */
#ifndef PORT_SETTINGS_RESET_H
#define PORT_SETTINGS_RESET_H

#include <ultra64.h>

/* In the order the Reset Settings page lists them. */
enum PortResetSection {
    PORT_RESET_ALL = 0,       /* every setting the table holds, all four pads */
    PORT_RESET_GENERAL,
    PORT_RESET_HUD,
    PORT_RESET_PORTOPTS,      /* and its two pages below */
    PORT_RESET_TWEAKS,
    PORT_RESET_FIXES,
    PORT_RESET_MPOPTS,
    PORT_RESET_IRONSIGHTS,    /* the seven Iron Sights subsections together */
    PORT_RESET_IS_AIM,
    PORT_RESET_IS_FEEDBACK,
    PORT_RESET_IS_ENEMIES,
    PORT_RESET_IS_CHALLENGES, /* FORK-141 */
    PORT_RESET_IS_HUD,
    PORT_RESET_IS_SYSTEM,
    PORT_RESET_IS_GRAPHICS,
    PORT_RESET_IS_ACHIEVEMENTS, /* FORK-136: only a build with RetroAchievements has its settings and its row */
    PORT_RESET_VIDEO,         /* and its two pages below */
    PORT_RESET_HD,            /* no row where HD Font has none (Apple TV, browser) */
    PORT_RESET_RENDERER,
    PORT_RESET_CLASSIC,
    PORT_RESET_AUDIO,
    PORT_RESET_MOUSEKB,
    PORT_RESET_PAD,           /* and its two pages below */
    PORT_RESET_HAPTICS,
    PORT_RESET_GYRO,
    PORT_RESET_CTLGENERAL,
    PORT_RESET_COUNT
};

/* portSettingsReset's device: every pad's own keys (padN_*) */
#define PORT_RESET_EVERY_PAD (-1)

/* The section's name as its page is called ("Video\n"). */
const char *portSettingsResetName(s32 section);
/* Its help line's key in port_option_help.c ("@reset_video"). */
const char *portSettingsResetHelpKey(s32 section);
/* How many Yes answers it takes: two for everything, one for a page. */
s32 portSettingsResetConfirmations(s32 section);
/* 1 = this build has the section's page: Achievements needs RetroAchievements, HD a player who can add fonts. */
s32 portSettingsResetHere(s32 section);
/* 1 = never reset (consent, hardware setup). */
s32 portSettingsResetNever(const char *key);
/* Puts the section back to its defaults, live, and saves once. `dev` is the
 * device whose page asked (its padN_ keys only; 0, the keyboard, has none),
 * or PORT_RESET_EVERY_PAD. */
void portSettingsReset(s32 section, s32 dev);

#endif
