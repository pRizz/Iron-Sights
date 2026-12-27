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

int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch)
{
    return mode != PORT_UPDATE_OFF && portUpdateOfferFits(rule) && hasDest && frontEnd && !watch;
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

int portUpdateOfferArrowStep(int wasLeft, int wasRight, int isLeft, int isRight)
{
    return (isRight && !wasRight) - (isLeft && !wasLeft);
}

int portUpdateOfferKeyIn(const char *bound, const char *key)
{
    const size_t length = strlen(key);

    for (;;) {
        const size_t name = strcspn(bound, ",");

        if (name == length && strncmp(bound, key, length) == 0) {
            return 1;
        }
        if (bound[name] == '\0') {
            return 0;
        }
        bound += name + 1;
    }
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
    if (strcmp(value, "never") == 0) {
        return PORT_UPDATE_ANSWER_NEVER;
    }
    return PORT_UPDATE_ANSWER_NONE;
}
