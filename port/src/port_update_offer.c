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
        return PORT_UPDATE_ANSWER_NEVER;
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

const char *portUpdateOfferAnswerText(int i)
{
    static const char *const texts[PORT_UPDATE_OFFER_ANSWERS] = {
        "Move and Update\n", "Later\n", "Don't Ask Again\n",
    };

    return i >= 0 && i < PORT_UPDATE_OFFER_ANSWERS ? texts[i] : NULL;
}

void portUpdateOfferQuestion(char *out, size_t size, long build)
{
    snprintf(out, size, "Build %ld is out. This copy cannot\nupdate itself where it is.\n"
                        "Move it to Applications and update?\n", build);
}

int portUpdateOfferResult(int pick)
{
    return pick == 0 ? PORT_UPDATE_ANSWER_YES : pick == 2 ? PORT_UPDATE_ANSWER_NEVER : PORT_UPDATE_ANSWER_LATER;
}

int portUpdateOfferTakes(int frames)
{
    return frames >= PORT_UPDATE_OFFER_SETTLE;
}

int portUpdateOfferKeeps(int answer)
{
    return answer == PORT_UPDATE_ANSWER_NEVER;
}

int portUpdateOfferTestAnswer(const char *value)
{
    if (value == NULL) {
        return PORT_UPDATE_ANSWER_NONE;
    }
    if (strcmp(value, "yes") == 0) {
        return PORT_UPDATE_ANSWER_YES;
    }
    if (strcmp(value, "later") == 0) {
        return PORT_UPDATE_ANSWER_LATER;
    }
    /* "no" is what the end-to-end runs still give. */
    if (strcmp(value, "never") == 0 || strcmp(value, "no") == 0) {
        return PORT_UPDATE_ANSWER_NEVER;
    }
    return PORT_UPDATE_ANSWER_NONE;
}
