/* The question's rules (port_update_offer.h, FORK-095 UPD-007). */
#include <stdio.h>
#include <string.h>

#include "port_update_app.h"
#include "port_update_gate.h"
#include "port_update_offer.h"

int portUpdateOfferFits(int rule)
{
    return rule == PORT_UPDATE_REPLACE_LOCKED || rule == PORT_UPDATE_REPLACE_OTHER_DISK ||
           rule == PORT_UPDATE_REPLACE_NO_DISK || rule == PORT_UPDATE_REPLACE_MARKED;
}

int portUpdateOfferHolds(int launch, int rule, int hasDest, int declined)
{
    return launch == PORT_UPDATE_LAUNCH_INSTALL && portUpdateOfferFits(rule) && hasDest && !declined;
}

int portUpdateOfferAsks(int held, int result, int rule, int hasDest, int declined)
{
    return held && result == PORT_UPDATE_AVAILABLE && portUpdateOfferFits(rule) && hasDest && !declined;
}

int portUpdateOfferAnswer(unsigned buttons, int frames)
{
    if (frames < PORT_UPDATE_OFFER_SETTLE) {
        return PORT_UPDATE_ANSWER_NONE;
    }
    if (buttons & PORT_UPDATE_OFFER_B) {
        return PORT_UPDATE_ANSWER_NO;
    }
    return buttons & (PORT_UPDATE_OFFER_A | PORT_UPDATE_OFFER_Z | PORT_UPDATE_OFFER_START) ?
           PORT_UPDATE_ANSWER_YES : PORT_UPDATE_ANSWER_NONE;
}

int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch)
{
    return mode != PORT_UPDATE_OFF && portUpdateOfferFits(rule) && hasDest && frontEnd && !watch;
}

void portUpdateOfferAcceptKeys(char *out, size_t size, const char *bound)
{
    int length = 0;

    while (bound[length] != '\0' && bound[length] != ',') {
        length++;
    }
    if (length == 0 || strcmp(bound, "(unbound)") == 0) {
        snprintf(out, size, "Click");
    } else if (length == (int) (sizeof("Return") - 1) && portUpdateStartsWith(bound, "Return")) {
        snprintf(out, size, "Enter or click");
    } else {
        snprintf(out, size, "%.*s or click", length, bound);
    }
}
