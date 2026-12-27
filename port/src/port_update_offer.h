#ifndef PORT_UPDATE_OFFER_H
#define PORT_UPDATE_OFFER_H
/* When the in-game updater moves a Mac's app that cannot replace itself: by
 * itself at a launch, or by the Updates page's button (port_update_offer.c,
 * FORK-095 UPD-007). Free of SDL and of files, so that test_update.sh can ask
 * every case; port_update_offer_ui.c starts the move. */

/* LAUNCH is an enum PortUpdateLaunch, RULE an enum PortUpdateReplace, RESULT an
 * enum PortUpdateResult and MODE an enum PortUpdateMode. */

/* 1 for a copy that can never replace itself where it is, though it may update:
 * the only one that is moved. */
int portUpdateOfferFits(int rule);
/* 1 when a launch's check is held because a move could follow it. */
int portUpdateOfferHolds(int launch, int rule, int hasDest);
/* 1 when the launch moves the app, without asking: that held check found a newer
 * build. */
int portUpdateOfferMoves(int held, int result, int rule, int hasDest);
/* 1 when the page's first button is Move and Update. */
int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch);

#endif
