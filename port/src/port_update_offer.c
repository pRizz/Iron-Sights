/* The rules of a Mac app's move (port_update_offer.h, FORK-095 UPD-007). */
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
