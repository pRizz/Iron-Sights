#ifndef PORT_MISSION_MARK_H
#define PORT_MISSION_MARK_H
#include <ultra64.h>

/* Mission Status Mark (FORK-147): a small mark at the top right of a solo
 * mission. A green check in a circle while every main objective is complete
 * and the mission can be finished; a red cross in a circle while an objective
 * has failed. This is the mark's state and its animation, with no drawing:
 * port_hud_mission_mark.inl places and draws it. */
enum {
    PORT_MISSION_MARK_NONE,
    PORT_MISSION_MARK_READY,
    PORT_MISSION_MARK_FAILED
};

/* Timer units, 60 a second. */
#define PORT_MISSION_MARK_FADE 18.0f     /* a mark that is no longer true leaves over 300 ms */
#define PORT_MISSION_MARK_SETTLED 180.0f /* every animation has ended and the mark is at rest by 3 s */
#define PORT_MISSION_MARK_REST 0.55f     /* a settled mark's opacity */
#define PORT_MISSION_MARK_GLIDE 18.0f    /* it moves between the objective card and its corner over 300 ms */

typedef struct {
    s32 kind; /* the mark drawn */
    f32 age;  /* since it began, held at PORT_MISSION_MARK_SETTLED */
    f32 fade; /* 1 while it is true, falling to 0 once it is not */
    f32 dock; /* 1 on the objective card, 0 in its corner */
} PortMissionMarkState;

typedef struct {
    s32 kind;
    f32 ring;      /* the share of the circle drawn, from the top clockwise */
    f32 strokes;   /* 0 to 1 the first stroke, 1 to 2 the second */
    f32 scale;     /* of the whole mark about its centre */
    f32 alpha;
    f32 flash;     /* 0 the mark's colour, 1 white */
    f32 pingScale; /* the radius of the ring that spreads from it, in radii */
    f32 pingAlpha; /* 0 while there is none */
    f32 dx, dy;    /* the mark's shake, in radii */
} PortMissionMarkFrame;

/* One step of `dt` timer units toward `target`. A new mark begins at once
 * where none is drawn; a drawn mark that is no longer the target fades out
 * first, and comes back without its entrance if it is the target again
 * before it has gone. */
void portMissionMarkAdvance(PortMissionMarkState *state, s32 target, f32 dt);
PortMissionMarkFrame portMissionMarkFrame(const PortMissionMarkState *state);
/* One step of the mark's place, after portMissionMarkAdvance: toward the
 * objective card while one is up (`card`), toward its corner otherwise. A
 * mark that has just begun is where it belongs at once. Returns how far it
 * is on the card, 0 to 1, eased at both ends. */
f32 portMissionMarkDock(PortMissionMarkState *state, s32 card, f32 dt);
/* How far a mark has arrived, 0 to 1: what shares its corner's row makes
 * room for it by this much rather than at once. */
f32 portMissionMarkPresence(const PortMissionMarkState *state);
#endif
