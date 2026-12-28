/* The rules of a Mac app's move (port_update_offer.h, FORK-095 UPD-007). */
#include <string.h>

#include "port_update_app.h"
#include "port_update_gate.h"
#include "port_update_offer.h"

int portUpdateOfferFits(int rule)
{
    return rule == PORT_UPDATE_REPLACE_LOCKED || rule == PORT_UPDATE_REPLACE_OTHER_DISK ||
           rule == PORT_UPDATE_REPLACE_NO_DISK || rule == PORT_UPDATE_REPLACE_MARKED;
}

int portUpdateOfferHolds(int launch, int rule, int hasDest)
{
    return launch == PORT_UPDATE_LAUNCH_INSTALL && portUpdateOfferFits(rule) && hasDest;
}

int portUpdateOfferMoves(int held, int result, int rule, int hasDest)
{
    return held && result == PORT_UPDATE_AVAILABLE && portUpdateOfferFits(rule) && hasDest;
}

int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch)
{
    return mode != PORT_UPDATE_OFF && portUpdateOfferFits(rule) && hasDest && frontEnd && !watch;
}

int portUpdateOfferOtherFirst(int result, const char *journalApp, int there, const char *thisApp)
{
    return result == PORT_UPDATE_BLOCKED && journalApp[0] != '\0' && there &&
           strcmp(journalApp, thisApp) != 0;
}

int portUpdateOfferDropped(int move, int atLaunch, int result)
{
    /* A move only checks and places, so "available" means it was not let
     * place. */
    return move && !atLaunch && result == PORT_UPDATE_AVAILABLE;
}

const char *portUpdateOfferDroppedLine(int i)
{
    return i == 0 ? "Not moved: a mission began.\n" : "Try again after the mission.\n";
}
