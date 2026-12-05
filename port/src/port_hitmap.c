/* Debrief hit map core (FORK-048): pure hit placement and figure layout.
 * Nothing here reads game state, so scripts/port/test_hitmap.c runs it
 * without a ROM. */
#include <math.h>
#include "bondaicommands.h"
#include "port_hitmap.h"

#define HITMAP_LEFT_FIRST  HIT_LEFT_FOOT
#define HITMAP_LEFT_LAST   HIT_LEFT_THIGH
#define HITMAP_LEFT_ARM0   HIT_LEFT_HAND
#define HITMAP_LEFT_ARM1   HIT_LEFT_SHOULDER
#define HITMAP_UNIT        65535.0f
#define HITMAP_FAR         1e30f
#define HITMAP_LEG_DROP    1.5707963f /* radians below horizontal */
#define HITMAP_ARM_DROP    1.1344640f /* 65 degrees */

/* Characters face +z in model space, so a front hit enters the high-z half. */
#define HITMAP_FORWARD_Z   1.0f

/* A node matrix's rows are its axes in view space, scaled by the model's
 * scale; dividing each projection by the row's squared length undoes both, as
 * modelTestRayIntersectsTransformedBBox does. */
s32 portHitMapRayToLocal(const Mtxf *mtx, const coord3d *origin, const coord3d *dir,
                         coord3d *localOrigin, coord3d *localDir)
{
    coord3d rel;
    s32 a;

    rel.x = origin->x - mtx->m[3][0];
    rel.y = origin->y - mtx->m[3][1];
    rel.z = origin->z - mtx->m[3][2];
    for (a = 0; a < 3; a++) {
        const f32 sq = mtx->m[a][0] * mtx->m[a][0] + mtx->m[a][1] * mtx->m[a][1] + mtx->m[a][2] * mtx->m[a][2];

        if (!(sq > 0.0f)) return FALSE;
        localOrigin->f[a] = (mtx->m[a][0] * rel.x + mtx->m[a][1] * rel.y + mtx->m[a][2] * rel.z) / sq;
        localDir->f[a] = (mtx->m[a][0] * dir->x + mtx->m[a][1] * dir->y + mtx->m[a][2] * dir->z) / sq;
    }
    return TRUE;
}

/* Slab test: where the ray's line first crosses into the box. A ray starting
 * inside still reports the entry behind its start, the surface it came through. */
s32 portHitMapBoxEntry(const struct bbox *box, const coord3d *origin, const coord3d *dir, coord3d *entry)
{
    f32 near = -HITMAP_FAR, far = HITMAP_FAR;
    s32 a;

    for (a = 0; a < 3; a++) {
        const f32 lo = box->f[a][0], hi = box->f[a][1];
        f32 t0, t1;

        if (dir->f[a] < 1e-9f && dir->f[a] > -1e-9f) {
            if (origin->f[a] < lo || origin->f[a] > hi) return FALSE;
            continue;
        }
        t0 = (lo - origin->f[a]) / dir->f[a];
        t1 = (hi - origin->f[a]) / dir->f[a];
        if (t0 > t1) { const f32 t = t0; t0 = t1; t1 = t; }
        if (t0 > near) near = t0;
        if (t1 < far) far = t1;
        if (near > far) return FALSE;
    }
    if (near <= -HITMAP_FAR) return FALSE;
    entry->x = origin->x + dir->x * near;
    entry->y = origin->y + dir->y * near;
    entry->z = origin->z + dir->z * near;
    return TRUE;
}

static u16 hitmapUnit(f32 value, f32 lo, f32 hi)
{
    f32 t = hi > lo ? (value - lo) / (hi - lo) : 0.5f;

    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (u16)(t * HITMAP_UNIT + 0.5f);
}

PortHitMapHit portHitMapPlace(s32 boxIndex, const struct bbox *box, const coord3d *entry,
                              const coord3d *localDir)
{
    PortHitMapHit hit;
    const f32 middle = (box->zmin + box->zmax) * 0.5f;
    const f32 depth = (entry->z - middle) * HITMAP_FORWARD_Z;

    hit.box = (u8)boxIndex;
    hit.weapon = 0;
    hit.damage = hit.overkill = 0;
    hit.u = hitmapUnit(entry->x, box->xmin, box->xmax);
    hit.v = hitmapUnit(entry->y, box->ymin, box->ymax);
    /* A side entry halfway along takes the half the bullet travelled toward. */
    hit.flags = (depth < 0.0f || (depth == 0.0f && localDir->z * HITMAP_FORWARD_Z > 0.0f)) ? PORT_HITMAP_BACK : 0;
    return hit;
}

s32 portHitMapFigureFind(const PortHitMapFigure *figure, s32 part, s32 ordinal)
{
    s32 i, first = -1;

    for (i = 0; i < figure->count; i++) {
        if (figure->boxes[i].part != part) continue;
        if (figure->boxes[i].ordinal == ordinal) return i;
        if (first < 0) first = i;
    }
    return first;
}

s32 portHitMapGroup(s32 part)
{
    switch (part) {
    case HIT_HEAD: return PORT_HITMAP_GROUP_HEAD;
    case HIT_CHEST: return PORT_HITMAP_GROUP_CHEST;
    case HIT_PELVIS: return PORT_HITMAP_GROUP_PELVIS;
    case HIT_LEFT_SHOULDER: case HIT_RIGHT_SHOULDER: return PORT_HITMAP_GROUP_UPPER_ARM;
    case HIT_LEFT_ARM: case HIT_RIGHT_ARM: return PORT_HITMAP_GROUP_FOREARM;
    case HIT_LEFT_HAND: case HIT_RIGHT_HAND: return PORT_HITMAP_GROUP_HAND;
    case HIT_LEFT_THIGH: case HIT_RIGHT_THIGH: return PORT_HITMAP_GROUP_THIGH;
    case HIT_LEFT_LEG: case HIT_RIGHT_LEG: return PORT_HITMAP_GROUP_SHIN;
    case HIT_LEFT_FOOT: case HIT_RIGHT_FOOT: return PORT_HITMAP_GROUP_FOOT;
    default: return -1;
    }
}

static u16 hitmapHealthUnits(f32 amount, f32 maxdamage)
{
    const f32 units = amount * PORT_HITMAP_HEALTH / maxdamage + 0.5f;

    if (!(units > 0.0f)) return 0;
    return units >= 65535.0f ? 65535 : (u16)units;
}

/* Health is how far damage has to climb to maxdamage, so the damage dealt is
 * the climb and a kill shot's overkill is how far it went past the top. */
void portHitMapDamageUnits(f32 before, f32 after, f32 maxdamage, u16 *damage, u16 *overkill)
{
    *damage = *overkill = 0;
    if (!(maxdamage > 0.0f) || !(after > before)) return;
    *damage = hitmapHealthUnits(after - before, maxdamage);
    if (after > maxdamage) *overkill = hitmapHealthUnits(after - (before > maxdamage ? before : maxdamage), maxdamage);
}

s32 portHitMapGunMatch(const PortHitMapHit *hit, s32 gun)
{
    return gun == PORT_HITMAP_ALL_GUNS || hit->weapon == gun;
}

void portHitMapStatsCompute(const PortHitMapFigure *figure, const PortHitMapHit *hits, s32 count,
                            s32 gun, PortHitMapStats *stats)
{
    static const PortHitMapStats empty;
    s32 i;

    *stats = empty;
    for (i = 0; i < count; i++) {
        const s32 group = hits[i].box < figure->count ? portHitMapGroup(figure->boxes[hits[i].box].part) : -1;
        const s32 kill = (hits[i].flags & PORT_HITMAP_KILL) != 0;
        PortHitMapGroupStats *g;

        if (group < 0 || !portHitMapGunMatch(&hits[i], gun)) continue;
        g = &stats->groups[group];
        g->hits++;
        g->kills += kill;
        g->damage += hits[i].damage;
        stats->hits++;
        stats->kills += kill;
        stats->damage += hits[i].damage;
        stats->overkill += hits[i].overkill;
    }
}

void portHitMapGunTallyReset(PortHitMapGunTally *tally)
{
    static const PortHitMapGunTally empty;

    *tally = empty;
    tally->pullGun = -1;
}

void portHitMapGunTallyAdd(PortHitMapGunTally *tally, s32 gun, s32 shotRegister)
{
    PortHitMapGunCounts *c;

    if (gun < 0 || gun >= ITEM_IDS_MAX) return;
    c = &tally->guns[gun];
    switch (shotRegister) {
    case SHOT_REGISTER_TOTAL:
        c->shots++;
        tally->pullGun = gun;
        tally->pullScored = FALSE;
        return;
    case SHOT_REGISTER_HEAD: c->head++; break;
    case SHOT_REGISTER_BODY: c->body++; break;
    case SHOT_REGISTER_LIMB: c->limb++; break;
    case SHOT_REGISTER_GUN: c->gun++; break;
    case SHOT_REGISTER_HAT: c->hat++; break;
    case SHOT_REGISTER_OBJECT: c->object++; break;
    default: return;
    }
    if (tally->pullGun == gun && !tally->pullScored) {
        c->hitShots++;
        tally->pullScored = TRUE;
    }
}

PortHitMapGunCounts portHitMapGunTotals(const PortHitMapGunTally *tally, s32 gun)
{
    PortHitMapGunCounts sum = { 0 };
    s32 i;

    if (gun != PORT_HITMAP_ALL_GUNS) return (gun >= 0 && gun < ITEM_IDS_MAX) ? tally->guns[gun] : sum;
    for (i = 0; i < ITEM_IDS_MAX; i++) {
        const PortHitMapGunCounts *c = &tally->guns[i];

        sum.shots += c->shots; sum.hitShots += c->hitShots;
        sum.head += c->head; sum.body += c->body; sum.limb += c->limb;
        sum.gun += c->gun; sum.hat += c->hat; sum.object += c->object;
    }
    return sum;
}

s32 portHitMapGunHits(const PortHitMapGunCounts *counts)
{
    return counts->head + counts->body + counts->limb + counts->gun + counts->hat;
}

s32 portHitMapGunAccuracy(const PortHitMapGunCounts *counts)
{
    const s32 hit = counts->hitShots < counts->shots ? counts->hitShots : counts->shots;

    if (counts->shots <= 0) return -1;
    return (hit * 200 + counts->shots) / (counts->shots * 2);
}

/* Sorts before: more hits, then more shots, then the lower item. */
static s32 hitmapGunBefore(const PortHitMapGunTally *tally, s32 a, s32 b)
{
    const s32 ha = portHitMapGunHits(&tally->guns[a]), hb = portHitMapGunHits(&tally->guns[b]);

    if (ha != hb) return ha > hb;
    if (tally->guns[a].shots != tally->guns[b].shots) return tally->guns[a].shots > tally->guns[b].shots;
    return a < b;
}

s32 portHitMapGunList(const PortHitMapGunTally *tally, s32 *guns, s32 max)
{
    s32 gun, n = 0;

    for (gun = 0; gun < ITEM_IDS_MAX; gun++) {
        s32 at;

        if (tally->guns[gun].shots <= 0 && portHitMapGunHits(&tally->guns[gun]) <= 0) continue;
        for (at = n; at > 0 && hitmapGunBefore(tally, gun, guns[at - 1]); at--) {
            if (at < max) guns[at] = guns[at - 1];
        }
        if (at < max) guns[at] = gun;
        if (n < max) n++;
    }
    return n;
}

static s32 hitmapLeftPart(s32 part)
{
    return (part >= HITMAP_LEFT_FIRST && part <= HITMAP_LEFT_LAST)
        || (part >= HITMAP_LEFT_ARM0 && part <= HITMAP_LEFT_ARM1);
}

static s32 hitmapRightPart(s32 part)
{
    return (part >= HIT_RIGHT_FOOT && part <= HIT_RIGHT_THIGH)
        || (part >= HIT_RIGHT_HAND && part <= HIT_RIGHT_SHOULDER);
}

/* The part a limb swings about: the thigh or shoulder that starts its chain. */
static s32 hitmapChainRoot(s32 part)
{
    if (part >= HIT_LEFT_FOOT && part <= HIT_LEFT_THIGH) return HIT_LEFT_THIGH;
    if (part >= HIT_RIGHT_FOOT && part <= HIT_RIGHT_THIGH) return HIT_RIGHT_THIGH;
    if (part >= HIT_LEFT_HAND && part <= HIT_LEFT_SHOULDER) return HIT_LEFT_SHOULDER;
    if (part >= HIT_RIGHT_HAND && part <= HIT_RIGHT_SHOULDER) return HIT_RIGHT_SHOULDER;
    return 0;
}

/* Legs hang straight down; arms leave the body this far below horizontal. */
static f32 hitmapChainDrop(s32 root)
{
    return (root == HIT_LEFT_THIGH || root == HIT_RIGHT_THIGH) ? HITMAP_LEG_DROP : HITMAP_ARM_DROP;
}

void portHitMapPose(PortHitMapFigure *figure)
{
    s32 i;

    for (i = 0; i < figure->count; i++) {
        PortHitMapBox *b = &figure->boxes[i];
        const s32 root = hitmapChainRoot(b->part);
        const s32 pivotBox = root ? portHitMapFigureFind(figure, root, 0) : -1;
        const f32 restX = b->jointX + (b->x0 + b->x1) * 0.5f;
        const f32 restY = b->jointY + (b->y0 + b->y1) * 0.5f;
        f32 px = b->jointX, py = b->jointY, angle = 0.0f, c, sn;

        if (root) {
            /* A bone runs along local x, out to the side it sits on. */
            const f32 out = (b->x0 + b->x1) >= 0.0f ? 1.0f : -1.0f;

            angle = -out * hitmapChainDrop(root);
            if (pivotBox >= 0) {
                px = figure->boxes[pivotBox].jointX;
                py = figure->boxes[pivotBox].jointY;
            }
        }
        c = cosf(angle);
        sn = sinf(angle);
        b->cx = px + (restX - px) * c - (restY - py) * sn;
        b->cy = py + (restX - px) * sn + (restY - py) * c;
        b->angle = angle;
        b->ax = c;
        b->ay = sn;
        b->hx = (b->x1 - b->x0) * 0.5f;
        b->hy = (b->y1 - b->y0) * 0.5f;
    }
}

/* Facing the viewer, the character's left side is on the screen's right. */
static f32 hitmapLeftSign(const PortHitMapFigure *figure)
{
    f32 balance = 0.0f;
    s32 i;

    for (i = 0; i < figure->count; i++) {
        const PortHitMapBox *b = &figure->boxes[i];

        if (hitmapLeftPart(b->part)) balance += b->cx;
        if (hitmapRightPart(b->part)) balance -= b->cx;
    }
    return balance < 0.0f ? -1.0f : 1.0f;
}

static void hitmapLocalPoint(const PortHitMapBox *b, f32 lx, f32 ly, f32 *x, f32 *y)
{
    *x = b->cx + lx * b->ax - ly * b->ay;
    *y = b->cy + lx * b->ay + ly * b->ax;
}

PortHitMapView portHitMapLayout(const PortHitMapFigure *figure, s32 back,
                                f32 x, f32 y, f32 w, f32 h)
{
    PortHitMapView view = { x + w * 0.5f, y + h * 0.5f, 0.0f, 0.0f, 0.0f, 0.0f };
    f32 minX = HITMAP_FAR, maxX = -HITMAP_FAR, minY = HITMAP_FAR, maxY = -HITMAP_FAR;
    f32 scale, sign;
    s32 i;

    /* Each part is drawn as the ellipse inscribed in its box. */
    for (i = 0; i < figure->count; i++) {
        const PortHitMapBox *b = &figure->boxes[i];
        const f32 ex = sqrtf(b->hx * b->ax * b->hx * b->ax + b->hy * b->ay * b->hy * b->ay);
        const f32 ey = sqrtf(b->hx * b->ay * b->hx * b->ay + b->hy * b->ax * b->hy * b->ax);

        if (b->cx - ex < minX) minX = b->cx - ex;
        if (b->cx + ex > maxX) maxX = b->cx + ex;
        if (b->cy - ey < minY) minY = b->cy - ey;
        if (b->cy + ey > maxY) maxY = b->cy + ey;
    }
    if (figure->count <= 0 || !(maxX > minX) || !(maxY > minY) || w <= 0.0f || h <= 0.0f) return view;
    scale = w / (maxX - minX);
    if (h / (maxY - minY) < scale) scale = h / (maxY - minY);
    sign = hitmapLeftSign(figure) * (back ? -1.0f : 1.0f);
    view.scaleX = scale * sign;
    view.scaleY = -scale;
    view.width = scale * (maxX - minX);
    view.height = scale * (maxY - minY);
    view.originX = x + w * 0.5f - view.scaleX * (minX + maxX) * 0.5f;
    view.originY = y + h * 0.5f + scale * (minY + maxY) * 0.5f;
    return view;
}

void portHitMapHitPoint(const PortHitMapFigure *figure, const PortHitMapHit *hit, f32 *x, f32 *y)
{
    const PortHitMapBox *b = &figure->boxes[hit->box];
    const f32 sx = hit->u / HITMAP_UNIT * 2.0f - 1.0f, sy = hit->v / HITMAP_UNIT * 2.0f - 1.0f;

    /* The elliptical grid mapping takes the box's square onto its inscribed
     * ellipse: centres stay put, sides land on the rim, corners just inside. */
    hitmapLocalPoint(b, sx * sqrtf(1.0f - sy * sy * 0.5f) * b->hx,
                     sy * sqrtf(1.0f - sx * sx * 0.5f) * b->hy, x, y);
}

s32 portHitMapDeathKind(s32 item, s32 byPlayer)
{
    if (!byPlayer) return PORT_HITMAP_DEATH_OTHERS;
    if (item == ITEM_FIST || item == ITEM_KNIFE) return PORT_HITMAP_DEATH_MELEE;
    if (item == ITEM_THROWKNIFE) return PORT_HITMAP_DEATH_THROWN;
    return PORT_HITMAP_DEATH_SHOT;
}

/* Only the tank's crush calls chrlvExplosionDamage outside a blast while the
 * player drives the tank; the tank's own shells arrive as blasts. */
s32 portHitMapBlastKind(s32 inBlast, s32 inTank)
{
    return (!inBlast && inTank) ? PORT_HITMAP_DEATH_RUNOVER : PORT_HITMAP_DEATH_EXPLOSION;
}

void portHitMapLethalNote(PortHitMapLethal *lethal, const void *chr)
{
    s32 i;

    for (i = 0; i < PORT_HITMAP_LETHAL_MAX; i++) {
        if (lethal->chrs[i] == chr) return;
    }
    lethal->chrs[lethal->next] = chr;
    lethal->next = (lethal->next + 1) % PORT_HITMAP_LETHAL_MAX;
}

s32 portHitMapLethalTake(PortHitMapLethal *lethal, const void *chr)
{
    s32 i;

    for (i = 0; i < PORT_HITMAP_LETHAL_MAX; i++) {
        if (lethal->chrs[i] != chr) continue;
        lethal->chrs[i] = NULL;
        return TRUE;
    }
    return FALSE;
}

#define LEGEND_ROOMY_LINES 6   /* tally lines the roomy layout fits */
#define LEGEND_LAST_ROW    312 /* the lowest row a line may start on, above the page's foot */
#define LEGEND_PITCH       12

PortHitMapLegendRows portHitMapLegendRows(s32 lines)
{
    static const PortHitMapLegendRows roomy = { { 180, 194, 208 }, 224, 250, LEGEND_PITCH };
    PortHitMapLegendRows tight = { { 176, 188, 200 }, 213, 236, LEGEND_PITCH };

    if (lines <= LEGEND_ROOMY_LINES) return roomy;
    if (tight.tally + (lines - 1) * tight.pitch > LEGEND_LAST_ROW) tight.pitch = (LEGEND_LAST_ROW - tight.tally) / (lines - 1);
    return tight;
}
