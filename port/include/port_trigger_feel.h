/* DualSense adaptive triggers (FORK-127): the pull each gun puts on the fire
 * trigger, and the bytes that ask the controller for it. Pure: no SDL and no
 * game headers, so the tests and the Apple path can use it as it is. */
#ifndef PORT_TRIGGER_FEEL_H
#define PORT_TRIGGER_FEEL_H

#include <stdint.h>

/* How a gun's trigger feels. FREE guns (fists, knives, thrown weapons and
 * anything unknown) leave the trigger without an effect. */
typedef enum
{
    PORT_TRIG_FREE,
    PORT_TRIG_PISTOL,
    PORT_TRIG_RIFLE,
    PORT_TRIG_SHOTGUN,
    PORT_TRIG_LAUNCHER
} PortTrigClass;

typedef enum
{
    PORT_TRIG_FX_OFF,
    PORT_TRIG_FX_WEAPON,
    PORT_TRIG_FX_VIBRATION
} PortTrigFxMode;

/* One trigger effect. Zones run 0-9 along the trigger's travel; strength
 * runs 1-8; frequency is in Hz and only Vibration uses it. */
typedef struct
{
    PortTrigFxMode mode;
    uint8_t start;
    uint8_t end;
    uint8_t strength;
    uint8_t frequency;
} PortTrigFx;

/* The three settings on Iron Sights > Combat Feedback. */
typedef struct
{
    int32_t level;      /* 0 Off, 1 Light, 2 Standard, 3 Heavy */
    int32_t breakShift; /* -1 Early, 0 Middle, 1 Late */
    int32_t rattle;     /* automatic fire rattles the trigger */
} PortTrigSettings;

/* The trigger class of a game item id (ITEM_IDS). */
PortTrigClass portTrigClassForItem(int32_t item);

/* The pull of a class's trigger: a Weapon effect that breaks at `end`, or Off
 * for a FREE class or with the feature off. */
PortTrigFx portTrigWeaponFx(PortTrigClass c, const PortTrigSettings *s);

/* The trigger while a class fires automatically: a Vibration from the break
 * at the gun's rate (clamped to 1-40 Hz), or the Weapon effect when the
 * rattle is switched off. */
PortTrigFx portTrigRattleFx(PortTrigClass c, const PortTrigSettings *s,
                            int32_t shotsPerSecond);

/* 1 when the two effects would feel the same on the pad. */
int32_t portTrigFxEqual(const PortTrigFx *a, const PortTrigFx *b);

/* The 11-byte DualSense trigger effect block for `fx` (modes 0x05 Off,
 * 0x25 Weapon, 0x26 Vibration). */
void portTrigEncodeDs5(const PortTrigFx *fx, uint8_t out[11]);

/* The SDL trigger axis value (0-32767) at the start of a zone (0-9). */
uint16_t portTrigZoneAxis(int32_t zone);

#endif
