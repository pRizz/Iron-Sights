/* Mission Status Mark (FORK-147): which mark a solo mission shows, where, and
 * its drawing. Private to port_hud.c, included after its state, phVector and
 * phOpacity. The animation itself is port_mission_mark.c. */

#define HUD_MARK_RADIUS 5.0f  /* native units: an 11-unit mark with its stroke */
#define HUD_MARK_WEIGHT 0.9f  /* the stroke's width */
#define HUD_MARK_PING 0.4f    /* the spreading ring's width */
#define HUD_MARK_GREEN 0x6edc7d00u
#define HUD_MARK_RED 0xe23c3800u

/* The card that announces a mark: the "all main objectives complete" cue
 * for the check, an objective's failure for the cross. */
static s32 phMarkCard(const HudToast *toast, s32 kind)
{
    return kind == PORT_MISSION_MARK_READY ? toast->index < 0 : toast->status == OBJECTIVESTATUS_FAILED;
}

/* The mark the mission's state asks for. While its card waits behind another
 * alert the mark waits too, so the two arrive together; with Objective
 * Alerts off there is no card and the mark comes at once. */
static s32 phMarkTarget(const HudState *h)
{
    const s32 kind = h->markFailed ? PORT_MISSION_MARK_FAILED
        : h->markReady ? PORT_MISSION_MARK_READY : PORT_MISSION_MARK_NONE;
    s32 i;
    /* A mark already drawn stays: a second failure does not take the cross away. */
    if (kind == PORT_MISSION_MARK_NONE || kind == h->mark.kind) return kind;
    if (h->toastCount < 2 || phMarkCard(&h->toasts[0], kind)) return kind;
    for (i = 1; i < h->toastCount; i++) if (phMarkCard(&h->toasts[i], kind)) return PORT_MISSION_MARK_NONE;
    return kind;
}

/* The mark's colour, toward white by `flash`. */
static u32 phMarkColor(s32 kind, f32 flash)
{
    const u32 base = kind == PORT_MISSION_MARK_READY ? HUD_MARK_GREEN : HUD_MARK_RED;
    u32 color = 0;
    s32 shift;
    for (shift = 8; shift <= 24; shift += 8) {
        const f32 channel = (f32)((base >> shift) & 255);
        color |= (u32)(channel + (255.0f - channel) * flash + 0.5f) << shift;
    }
    return color | 255;
}

/* The mark's place (FORK-147): on the objective card while one is up, at its
 * right end on its middle line, and in the view's top right corner
 * otherwise. It stays through a card's change to the next one waiting and
 * leaves as the last one fades. */
static s32 phMarkOnCard(const HudState *h)
{
    return phOptions[2] && h->toastCount && (h->toastTime >= HUD_TOAST_FADE || h->toastCount > 1);
}

static Gfx *phDrawMissionMark(Gfx *g, HudState *h)
{
    PortMissionMarkFrame f;
    PortHudBox box;
    f32 x, y, radius, dock;
    u32 color;
    s32 shape;
    if (!phOptions[7] || getPlayerCount() != 1) {
        memset(&h->mark, 0, sizeof(h->mark)); /* turned on again, it makes its entrance */
        return g;
    }
    /* Advanced where it is drawn: a mark earned while the HUD is hidden
     * makes its entrance when the HUD returns. */
    portMissionMarkAdvance(&h->mark, phMarkTarget(h), g_GlobalTimerDelta);
    dock = portMissionMarkDock(&h->mark, phMarkOnCard(h), g_GlobalTimerDelta);
    f = portMissionMarkFrame(&h->mark);
    if (f.kind == PORT_MISSION_MARK_NONE || f.alpha <= 0 || dynGetFreeGfx2(g) < 560) return g;
    box = portHudMissionMarkBox(PORT_HUD_MISSION_MARK_SIZE, (1.0f - dock) * portMissionMarkPresence(&h->mark));
    x = box.x + HUD_MARK_RADIUS;
    y = box.y + HUD_MARK_RADIUS;
    /* The card's right end is the view's right margin; the mark's box is 5 in from it. */
    x += (viGetViewLeft() + viGetViewWidth() - 8 - 5 - HUD_MARK_RADIUS - x) * dock + HUD_MARK_RADIUS * f.dx;
    y += (portHudObjectiveTop() + 15 - y) * dock + HUD_MARK_RADIUS * f.dy;
    radius = HUD_MARK_RADIUS * f.scale;
    color = phMarkColor(f.kind, f.flash);
    shape = f.kind == PORT_MISSION_MARK_READY ? 10 : 11;
    /* With HUD Layout Wide its corner is at the window's right edge, as the
     * ammo is, and the card is not: the anchor's reach goes with the mark. */
    if (hudAnchorsToEdges()) {
        g->words.w0 = ((u32)0x3a << 24) | (0x00FFFFFF & ~(u32)0x70); /* as PORT_HUD_ANCHOR */
        g->words.w1 = PORT_HUD_ANCHOR_RIGHT | 0x01000000u | ((u32)(portHudSlide() * (1.0f - dock) * 255.0f + 0.5f) << 16);
        g++;
    }
    /* A dark stroke under the coloured one keeps it legible on a bright sky. */
    g = phVector(g, shape + 2, x, y, radius, HUD_MARK_WEIGHT * f.scale, f.ring, f.strokes,
        phOpacity(0x000000ff, f.alpha * 0.55f));
    g = phVector(g, shape, x, y, radius, HUD_MARK_WEIGHT * f.scale, f.ring, f.strokes, phOpacity(color, f.alpha));
    if (f.pingAlpha > 0)
        g = phVector(g, shape, x, y, radius * f.pingScale, HUD_MARK_PING, 1, 0, phOpacity(color, f.alpha * f.pingAlpha));
    if (hudAnchorsToEdges()) PORT_HUD_ANCHOR_OFF(g);
    return g;
}
