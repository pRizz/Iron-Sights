#ifndef PORT_UPDATE_GATE_H
#define PORT_UPDATE_GATE_H
/* The rules of the in-game updater on a Mac, kept free of SDL and of files so
 * that test_update.sh can ask every case (port_update_gate.c, FORK-095
 * UPD-006). port_update_ui.c holds the state and the answers. */

#include "port_update_files.h"

/* Who may act: the worker, which swaps the running app, or the game, which
 * leaves the front end for a mission. Never both: whichever moves the state
 * out of FRONT first has it, and the other waits or gives way. */
enum PortUpdateGate {
    PORT_UPDATE_GATE_AWAY,           /* a mission loads or plays; also before the first frame */
    PORT_UPDATE_GATE_FRONT,          /* the front end, and no swap under way */
    PORT_UPDATE_GATE_SWAPPING,       /* the worker swaps, or has, and is not collected */
    PORT_UPDATE_GATE_SWAPPING_AWAY,  /* the same, and the game has said it leaves */
    PORT_UPDATE_GATES
};

enum PortUpdateGateEvent {
    PORT_UPDATE_GATE_TITLE_FRAME,  /* the game draws a frame of the front end */
    PORT_UPDATE_GATE_ASK,          /* the worker asks to swap: granted only from FRONT */
    PORT_UPDATE_GATE_LEAVE,        /* a mission is about to load: the game waits only from SWAPPING */
    PORT_UPDATE_GATE_COLLECT,      /* the game takes the run's result */
    PORT_UPDATE_GATE_EVENTS
};

int portUpdateGateNext(int state, int event);

/* Whether this copy can be replaced, and the first reason it cannot. */
enum PortUpdateReplace {
    PORT_UPDATE_REPLACE_OK,
    PORT_UPDATE_REPLACE_INELIGIBLE,
    PORT_UPDATE_REPLACE_LOCKED,      /* its folder, or the app, takes no rename by this user */
    PORT_UPDATE_REPLACE_OTHER_DISK,  /* no rename reaches its data's disk */
    PORT_UPDATE_REPLACE_NO_DISK,     /* the app's disk, or its data's, cannot be read */
    PORT_UPDATE_REPLACE_MARKED       /* the mark names the app now at its path */
};

/* 1 when the mark names the app now at APP, whose inode number is ID: the path
 * and, for a mark that has one, the number. An app put there by hand has
 * another number, and so is not marked. */
int portUpdateMarked(const struct PortUpdateState *state, const char *app, unsigned long long id);
/* sameDisk as portMacSameDisk answers: 1, 0, or -1 for unknown. */
int portUpdateReplaceRule(int eligible, int replaceable, int sameDisk, int marked);
/* The reason in words; NULL for OK and INELIGIBLE, which has its own note. */
const char *portUpdateReplaceReason(int rule);
/* 1 when the launch's install may install, 0 when it only checks. FORCE
 * (--update-now) tries a marked copy again, and a swap that then succeeds
 * clears the mark; another app put at the path is not marked at all. */
int portUpdateLaunchMayInstall(int rule, int force);

#endif
