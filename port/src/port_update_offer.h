#ifndef PORT_UPDATE_OFFER_H
#define PORT_UPDATE_OFFER_H
/* When the in-game updater asks a Mac's player to move an app that cannot
 * replace itself, and what an answer is (port_update_offer.c, FORK-095
 * UPD-007). Free of SDL and of files, so that test_update.sh can ask every
 * case; port_update_offer_ui.c holds the question. */
#include <stddef.h>

#define PORT_UPDATE_OFFER_SETTLE 30  /* frames before an answer counts */

/* LATER asks again at the next launch; NEVER is kept. */
enum PortUpdateAnswer {
    PORT_UPDATE_ANSWER_NONE,
    PORT_UPDATE_ANSWER_YES,
    PORT_UPDATE_ANSWER_LATER,
    PORT_UPDATE_ANSWER_NEVER,
};

#define PORT_UPDATE_OFFER_ANSWERS 3  /* Move and Update, Later, Don't Ask Again */
#define PORT_UPDATE_OFFER_LIT 1      /* Later: a press by mistake changes nothing */
#define PORT_UPDATE_OFFER_DIM 0x00000080u  /* over the legal screen, behind the dialog: black at half */

/* LAUNCH is an enum PortUpdateLaunch, RULE an enum PortUpdateReplace, RESULT an
 * enum PortUpdateResult and MODE an enum PortUpdateMode. */

/* 1 for a copy that can never replace itself where it is, though it may update:
 * the only one a move is offered to. */
int portUpdateOfferFits(int rule);
/* 1 when a launch's check is held because a question could follow it. */
int portUpdateOfferHolds(int launch, int rule, int hasDest, int declined);
/* 1 when the launch asks: that held check found a newer build. */
int portUpdateOfferAsks(int held, int result, int rule, int hasDest, int declined);
/* 1 when the page's first button is Move and Update. */
int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch);
/* The dialog's answer at I, with its newline; NULL past them. */
const char *portUpdateOfferAnswerText(int i);
/* The dialog's question, naming BUILD, in three lines. */
void portUpdateOfferQuestion(char *out, size_t size, long build);
/* The answer of a dialog closed on PICK; a cancel or anything else is Later,
 * so that only a chosen answer moves the app or stops the asking. */
int portUpdateOfferResult(int pick);
/* 1 when an answer is taken, the question having been shown for FRAMES. */
int portUpdateOfferTakes(int frames);
/* 1 when ANSWER is one to keep in the updater's state. */
int portUpdateOfferKeeps(int answer);
/* GE_UPDATE_TEST_ANSWER's VALUE, NULL when unset, as an answer. */
int portUpdateOfferTestAnswer(const char *value);

#endif
