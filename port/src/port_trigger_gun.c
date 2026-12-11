/* DualSense adaptive triggers (FORK-127): reads the current player's hands
 * once a gun tick and notes the gun that fires next. Only reads the state
 * gunfire.c already keeps. */
#include <ultra64.h>
#include <bondconstants.h>
#include "game/gun.h"
#include "game/lv.h"
#include "game/player.h"
#include "game/frametiming.h"
#include "port_trigger_feel.h"
#include "port_trigger_gun.h"
#ifdef GE_RUMBLE_LAB
#include <music.h>
#include <snd.h>
#include "port_rumble_lab.h"
#endif

/* gunfire.c: a melee weapon, or a gun with a round in its magazine. */
extern s32 gunCanUseWeapon(enum GUNHAND hand);

static s32 trigHandCanFire(s32 hand)
{
    return g_CurrentPlayer->hands[hand].weapon_action_state == GUN_ANIM_STATE_IDLE
        && gunCanUseWeapon((enum GUNHAND) hand);
}

static s32 trigHandFiring(s32 hand)
{
    return g_CurrentPlayer->hands[hand].weapon_action_state == GUN_ANIM_STATE_FIRE;
}

/* Shots a second at a held automatic gun's rate: the game fires every
 * `rate` gun ticks, each tick `portTickCadence` 60 Hz fields long. */
static s32 trigShotsPerSecond(s32 item)
{
    const s32 rate = bondwalkItemGetAutomaticFiringRate((ITEM_IDS) item);
    const s32 cadence = portTickCadence > 0 ? portTickCadence : 1;
    if (rate <= 0) return 0;
    return 60 / (rate * cadence);
}

void portTrigGunClick(void)
{
    portTrigNoteClick(get_cur_playernum());
#ifdef GE_RUMBLE_LAB
    portRumbleLabNoteClick(); /* FORK-129 */
#endif
}

void portTrigGunTick(int32_t dualHold)
{
    const s32 right = getCurrentPlayerWeaponId(GUNRIGHT);
    const s32 left = getCurrentPlayerWeaponId(GUNLEFT);
    const s32 dual = right != ITEM_UNARMED && left != ITEM_UNARMED;
    s32 hand = g_CurrentPlayer->current_trigger_hand & 1;
    PortTrigGun gun;

#ifdef GE_RUMBLE_LAB
    /* FORK-129: the panel's Replay is the reload's click, as gunfire.c
     * plays it, without a reload. */
    if (portRumbleLabTakeReplay())
    {
        portTrigGunClick();
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_RIFLECOCK_SFX, NULL);
    }
#endif
    /* Not dual wielding: the game fires the hand that holds the gun. */
    if (!dual && getCurrentPlayerWeaponId((enum GUNHAND) hand) == ITEM_UNARMED)
    {
        hand = 1 - hand;
    }

    const struct hand *held = &g_CurrentPlayer->hands[hand];
    const s32 rate = bondwalkItemGetAutomaticFiringRate(
        (ITEM_IDS) getCurrentPlayerWeaponId((enum GUNHAND) hand));

    gun.item = getCurrentPlayerWeaponId((enum GUNHAND) hand);
    gun.canFire = dual ? (trigHandCanFire(GUNRIGHT) || trigHandCanFire(GUNLEFT))
                       : trigHandCanFire(hand);
    if (lvlGetControlsLockedFlag() != 0) gun.canFire = 0;

    /* Automatic fire from the second shot of a hold, so a tap never buzzes. */
    gun.autoFiring = held->weapon_action_state == GUN_ANIM_STATE_FIRE
        && held->weapon_hold_time != 0 && rate > 0 && held->field_88C >= rate;
    gun.shotsPerSecond = trigShotsPerSecond(gun.item);
    gun.automatic = rate > 0;
    gun.loadout = right | (left << 8);
    portTrigApplyDualHold(&gun, dual && dualHold && g_CurrentPlayer->trigger_down,
                          trigHandFiring(GUNRIGHT) || trigHandFiring(GUNLEFT));

    portTrigNoteGun(get_cur_playernum(), &gun);
}
