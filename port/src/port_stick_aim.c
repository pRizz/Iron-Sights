/* Look and ADS Sensitivity (FORK-126): each tick of a player, tell
 * input_pc.c whether that player aims, so ADS Sensitivity slows that pad's
 * Look stick alone. Player N's pad is slot N, as joy_port.c reads it.
 *
 * Called from portAimAssistTick, the controller-aiming tick that bondview2.c
 * runs for every player right after portAdsTick: bondview2.c and joy_port.c
 * are strict hand-gallery inputs (AGENTS.md), and this changes no picture. */
#include <ultra64.h>
#include <bondtypes.h>
#include "game/player.h"
#include "port_ads.h"
#include "port_stick_scale.h"

extern s32 get_cur_playernum(void);
extern s32 portBondControlsLive(void); /* bondview2.c: controls are live */

void portStickAimTick(void)
{
#ifdef GE_VIDEO
    extern void portInputPadAiming(s32 slot, s32 aiming); /* input_pc.c */

    /* ADS, or the original aim mode's crosshair, which the Look stick also
     * moves. The pad is read before the tick, so the stick follows the tick
     * before. */
    portInputPadAiming(get_cur_playernum(),
                       portBondControlsLive() && (portAdsActive() || g_CurrentPlayer->insightaimmode));
#endif
}
