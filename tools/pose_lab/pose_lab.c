/* Pose Lab (FORK-113): the figures the lab can change and what it shows.
 * Compiled only with -DGE_POSE_LAB=ON; port/include/port_pose_lab.h has the
 * contract and scripts/port/pose_lab.md the guide. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "port_pose_lab.h"

#define LAB_SHOTS 32
#define LAB_SHOT_NAME 64
#define LAB_SETTLE_TICKS 12

typedef struct {
    unsigned char known, changed;
    float base[3], value[3];
} LabFigure;

typedef struct {
    LabFigure figures[POSE_LAB_PARAM_COUNT];
    char shots[LAB_SHOTS][LAB_SHOT_NAME];
    int shotCount;
} LabGun;

/* The guns with a sight pose on the review fixture. The taser, watch laser
 * and throwing knife turn native models by their own paths and are left out. */
static const PortPoseLabItem sItems[] = {
    { ITEM_WPPK,          "ITEM_WPPK",          "PP7" },
    { ITEM_WPPKSIL,       "ITEM_WPPKSIL",       "PP7 (silenced)" },
    { ITEM_TT33,          "ITEM_TT33",          "DD44 Dostovei" },
    { ITEM_SKORPION,      "ITEM_SKORPION",      "Klobb" },
    { ITEM_AK47,          "ITEM_AK47",          "KF7 Soviet" },
    { ITEM_UZI,           "ITEM_UZI",           "ZMG (9mm)" },
    { ITEM_MP5K,          "ITEM_MP5K",          "D5K Deutsche" },
    { ITEM_MP5KSIL,       "ITEM_MP5KSIL",       "D5K (silenced)" },
    { ITEM_SPECTRE,       "ITEM_SPECTRE",       "Phantom" },
    { ITEM_M16,           "ITEM_M16",           "AR33 Assault Rifle" },
    { ITEM_FNP90,         "ITEM_FNP90",         "RC-P90" },
    { ITEM_SHOTGUN,       "ITEM_SHOTGUN",       "Shotgun" },
    { ITEM_AUTOSHOT,      "ITEM_AUTOSHOT",      "Automatic Shotgun" },
    { ITEM_SNIPERRIFLE,   "ITEM_SNIPERRIFLE",   "Sniper Rifle" },
    { ITEM_RUGER,         "ITEM_RUGER",         "Cougar Magnum" },
    { ITEM_GOLDENGUN,     "ITEM_GOLDENGUN",     "Golden Gun" },
    { ITEM_SILVERWPPK,    "ITEM_SILVERWPPK",    "Silver PP7" },
    { ITEM_GOLDWPPK,      "ITEM_GOLDWPPK",      "Gold PP7" },
    { ITEM_LASER,         "ITEM_LASER",         "Moonraker Laser" },
    { ITEM_GRENADELAUNCH, "ITEM_GRENADELAUNCH", "Grenade Launcher" },
    { ITEM_ROCKETLAUNCH,  "ITEM_ROCKETLAUNCH",  "Rocket Launcher" },
};
#define LAB_ITEMS ((int)(sizeof(sItems) / sizeof(sItems[0])))

#define GRIPS "Grip points"
#define HIP "Hip fit of the support hand"
#define ARM "Arm, shared by gun class"
#define SIGHT "Gun in ADS"
static const PortPoseLabParamInfo sParams[POSE_LAB_PARAM_COUNT] = {
    [POSE_LAB_GRIP_TRIGGER] = { "grip.trigger", "Trigger grip", GRIPS, "port/src/ads_hands.c sAdsGrips[].trigger",
        "Centre of the trigger hand's palm, in weapon-local view units: x right, y up, z towards the muzzle.", 3, 0, 0.05f },
    [POSE_LAB_GRIP_SUPPORT] = { "grip.support", "Support grip", GRIPS, "port/src/ads_hands.c sAdsGrips[].support",
        "Centre of the support hand's palm, in weapon-local view units. Keep x above 0: test_ads.c wants it on the gun's left.", 3, 0, 0.05f },
    [POSE_LAB_HIP_SUPPORT] = { "hip.support", "Support offset", HIP, "port/src/ads_hands.c sAdsHipGrips[].support",
        "Added to the support grip at the hip; fades out as the gun rises.", 3, 0, 0.05f },
    [POSE_LAB_HIP_CANT] = { "hip.cant", "Cant", HIP, "port/src/ads_hands.c sAdsHipGrips[].cant",
        "Added outward roll of the support hand at the hip.", 1, 0, 0.01f },
    [POSE_LAB_HIP_ELBOW] = { "hip.elbow", "Elbow offset", HIP, "port/src/ads_hands.c sAdsHipGrips[].elbow",
        "Added to the carried support elbow at the hip, in camera units.", 3, 0, 0.25f },
    [POSE_LAB_HIP_BEHIND] = { "hip.behind", "Behind the gun", HIP, "port/src/ads_hands.c sAdsHipGrips[].behind",
        "The support hand draws before the gun, which then covers all of it that overlaps.", 1, 1, 1.0f },
    [POSE_LAB_HIP_TILT] = { "hip.tilt", "Tilt", HIP, "port/src/ads_hands.c sAdsHipGrips[].tilt",
        "Leans the support hand towards the gun's up, so the thumb leaves the barrel's line. Keep it moderate.", 1, 0, 0.01f },
    [POSE_LAB_HIP_GIRTH] = { "hip.girth", "Forearm girth", HIP, "port/src/ads_hands.c sAdsHipGrips[].girth",
        "The support forearm behind the cuff is this many times fuller. 0 leaves it as it is.", 1, 0, 0.01f },
    [POSE_LAB_HIP_WRIST_DEPTH] = { "hip.wristDepth", "Wrist depth", HIP, "port/src/ads_hands.c sAdsHipGrips[].wristDepth",
        "Scale of the wrist, cuff and watch from palm to back. 0 leaves it as it is. A new wrist scale needs the owner's request.", 1, 0, 0.01f },
    [POSE_LAB_HIP_WRIST_WIDTH] = { "hip.wristWidth", "Wrist width", HIP, "port/src/ads_hands.c sAdsHipGrips[].wristWidth",
        "Scale of the wrist, cuff and watch across. 0 leaves it as it is.", 1, 0, 0.01f },
    [POSE_LAB_ARM_SCALE] = { "arm.scale", "Arm scale", ARM, "port/src/ads_hands.c adsArmScale()",
        "Multiplies the whole generated hand, wrist and forearm about the grip. The game sets it by a switch over guns, not a table row.", 1, 0, 0.005f },
    [POSE_LAB_ELBOW_TRIGGER] = { "elbow.trigger", "Trigger elbow", ARM, "port/src/ads_hands.c adsElbow()",
        "Camera-space target of the trigger elbow at a settled ADS. The game has one for shouldered guns and one for the rest; a figure for one gun needs a new per-gun rule.", 3, 0, 0.25f },
    [POSE_LAB_ELBOW_SUPPORT] = { "elbow.support", "Support elbow", ARM, "port/src/ads_hands.c adsElbow()",
        "Camera-space target of the support elbow at a settled ADS. The game has one for every gun; a figure for one gun needs a new per-gun rule.", 3, 0, 0.25f },
    [POSE_LAB_SIGHT_HEIGHT] = { "ads.sightHeight", "Sight height", SIGHT, "port/src/joy_port.c sAdsPoses[].sightHeight",
        "How far the muzzle sits below the aim point, in view units.", 1, 0, 0.01f },
    [POSE_LAB_SIGHT_DISTANCE] = { "ads.distance", "Eye distance", SIGHT, "port/src/joy_port.c sAdsPoses[].distance",
        "How far the gun's origin sits in front of the eye, in view units.", 1, 0, 0.05f },
    [POSE_LAB_SIGHT_PITCH] = { "ads.pitch", "Pitch", SIGHT, "port/src/joy_port.c sAdsPoses[].pitch",
        "Radians; negative raises the muzzle.", 1, 0, 0.001f },
    [POSE_LAB_SIGHT_X] = { "ads.sightX", "Sight X", SIGHT, "port/src/joy_port.c sAdsPoses[].sightX",
        "View units the sight tip sits right of the muzzle axis. The rocket launcher ignores it.", 1, 0, 0.005f },
    [POSE_LAB_ROLL] = { "ads.roll", "Roll", SIGHT, "port/src/joy_port.c portAdsWeaponRoll()",
        "Radians about the view axis. The game sets it by a rule (the rocket launcher only), not a table row.", 1, 0, 0.005f },
};

static LabGun sGuns[LAB_ITEMS];
static PortPoseLabView sView = { ITEM_AK47, 0, 1, 0, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static int sPrimeItem = -1;

static int labIndex(int item)
{
    int i;
    for (i = 0; i < LAB_ITEMS; i++) {
        if (sItems[i].id == item) return i;
    }
    return -1;
}

static LabFigure *labFigure(int item, int param)
{
    const int index = labIndex(item);
    if (index < 0 || param < 0 || param >= POSE_LAB_PARAM_COUNT) return NULL;
    return &sGuns[index].figures[param];
}

int portPoseLabActive(void)
{
    static int active = -1;
    if (active < 0) {
        const char *value = getenv("GE_POSE_LAB");
        active = value != NULL && *value != '\0' && strcmp(value, "0") != 0;
    }
    return active;
}

void portPoseLabFilter(int item, int param, float *values, int count)
{
    LabFigure *figure;
    int i;
    if (!portPoseLabActive()) return;
    figure = labFigure(item, param);
    if (figure == NULL || count != sParams[param].count) return;
    for (i = 0; i < count; i++) figure->base[i] = values[i];
    figure->known = 1;
    if (!figure->changed) return;
    for (i = 0; i < count; i++) values[i] = figure->value[i];
}

int portPoseLabContextItem(void)
{
    return sPrimeItem >= 0 ? sPrimeItem : sView.item;
}

void portPoseLabPrimeBegin(int item) { sPrimeItem = item; }
void portPoseLabPrimeEnd(void) { sPrimeItem = -1; }

PortPoseLabView *portPoseLabView(void) { return &sView; }

/* The orbit camera. A camera-space point x becomes (x - pivot) R + pivot +
 * move, where R turns about the view's up by yaw and then about its right by
 * pitch, and move is the pan and the step back. The game's matrices take a
 * row vector on the left, so that transform goes before the projection:
 * out = orbit * projection. */
int portPoseLabOrbitOn(void)
{
    return portPoseLabActive() && sView.orbit;
}

void portPoseLabOrbitReset(void)
{
    sView.orbit = 0;
    sView.yaw = sView.pitch = sView.distance = sView.panX = sView.panY = 0.0f;
}

const float *portPoseLabOrbitProjection(const float *projection, const float *pivot)
{
    static float out[16];
    float orbit[4][4];
    const float cy = cosf(sView.yaw), sy = sinf(sView.yaw), cp = cosf(sView.pitch), sp = sinf(sView.pitch);
    const float move[3] = { sView.panX, sView.panY, -sView.distance };
    int row, column, k;
    if (!portPoseLabOrbitOn()) return projection;
    /* Ry(yaw) then Rx(pitch), each as the game's matrixmath.c writes it. */
    orbit[0][0] = cy;   orbit[0][1] = sy * sp;  orbit[0][2] = -sy * cp; orbit[0][3] = 0.0f;
    orbit[1][0] = 0.0f; orbit[1][1] = cp;       orbit[1][2] = sp;       orbit[1][3] = 0.0f;
    orbit[2][0] = sy;   orbit[2][1] = -cy * sp; orbit[2][2] = cy * cp;  orbit[2][3] = 0.0f;
    for (column = 0; column < 3; column++) {
        orbit[3][column] = pivot[column] + move[column]
            - (pivot[0] * orbit[0][column] + pivot[1] * orbit[1][column] + pivot[2] * orbit[2][column]);
    }
    orbit[3][3] = 1.0f;
    for (row = 0; row < 4; row++) {
        for (column = 0; column < 4; column++) {
            float sum = 0.0f;
            for (k = 0; k < 4; k++) sum += orbit[row][k] * projection[k * 4 + column];
            out[row * 4 + column] = sum;
        }
    }
    return out;
}
int portPoseLabItemCount(void) { return LAB_ITEMS; }

const PortPoseLabItem *portPoseLabItemAt(int index)
{
    return index >= 0 && index < LAB_ITEMS ? &sItems[index] : NULL;
}

const PortPoseLabItem *portPoseLabItemById(int item)
{
    return portPoseLabItemAt(labIndex(item));
}

const PortPoseLabItem *portPoseLabItemByEnum(const char *enumName)
{
    int i;
    for (i = 0; i < LAB_ITEMS; i++) {
        if (strcmp(sItems[i].enumName, enumName) == 0) return &sItems[i];
    }
    return NULL;
}

const PortPoseLabParamInfo *portPoseLabParamInfo(int param)
{
    return param >= 0 && param < POSE_LAB_PARAM_COUNT ? &sParams[param] : NULL;
}

int portPoseLabParamByKey(const char *key)
{
    int param;
    for (param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        if (strcmp(sParams[param].key, key) == 0) return param;
    }
    return -1;
}

int portPoseLabKnown(int item, int param)
{
    const LabFigure *figure = labFigure(item, param);
    return figure != NULL && figure->known;
}

int portPoseLabChanged(int item, int param)
{
    const LabFigure *figure = labFigure(item, param);
    return figure != NULL && figure->changed;
}

int portPoseLabItemChanged(int item)
{
    int param;
    for (param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        if (portPoseLabChanged(item, param)) return 1;
    }
    return 0;
}

int portPoseLabAnyChanged(void)
{
    int i;
    for (i = 0; i < LAB_ITEMS; i++) {
        if (portPoseLabItemChanged(sItems[i].id)) return 1;
    }
    return 0;
}

const float *portPoseLabBase(int item, int param)
{
    const LabFigure *figure = labFigure(item, param);
    return figure != NULL ? figure->base : NULL;
}

const float *portPoseLabValue(int item, int param)
{
    const LabFigure *figure = labFigure(item, param);
    if (figure == NULL) return NULL;
    return figure->changed ? figure->value : figure->base;
}

void portPoseLabSet(int item, int param, const float *values)
{
    LabFigure *figure = labFigure(item, param);
    int i, same = 1;
    if (figure == NULL) return;
    for (i = 0; i < sParams[param].count; i++) {
        figure->value[i] = sParams[param].flag ? (values[i] != 0.0f) : values[i];
        if (figure->value[i] != figure->base[i]) same = 0;
    }
    /* An unknown figure has no base to compare with yet: a loaded file may
     * set it before its gun is primed. */
    figure->changed = !figure->known || !same;
}

void portPoseLabReset(int item, int param)
{
    LabFigure *figure = labFigure(item, param);
    if (figure != NULL) figure->changed = 0;
}

void portPoseLabResetItem(int item)
{
    int param;
    for (param = 0; param < POSE_LAB_PARAM_COUNT; param++) portPoseLabReset(item, param);
}

void portPoseLabResetAll(void)
{
    int i;
    for (i = 0; i < LAB_ITEMS; i++) portPoseLabResetItem(sItems[i].id);
}

const char *portPoseLabFilePath(void)
{
    const char *path = getenv("GE_POSE_LAB_FILE");
    return path != NULL && *path != '\0' ? path : "pose-lab-export.json";
}

/* Drag handles: see port_pose_lab.h. Hand 0 is the support hand, 1 the
 * trigger hand, as the pose code counts them. */
static const struct { int param, hand, elbow; } sHandles[POSE_LAB_HANDLES] = {
    { POSE_LAB_GRIP_TRIGGER, 1, 0 }, { POSE_LAB_GRIP_SUPPORT, 0, 0 }, { POSE_LAB_HIP_SUPPORT, 0, 0 },
    { POSE_LAB_ELBOW_TRIGGER, 1, 1 }, { POSE_LAB_ELBOW_SUPPORT, 0, 1 }, { POSE_LAB_HIP_ELBOW, 0, 1 },
};
static int sHandle = -1;       /* the chosen figure */
static int sProbeStep = -1;    /* the probe under way, or -1 */
static LabFigure *sProbeFigure;
static LabFigure sProbeSaved;
static float sProbePoints[4][2][2][3]; /* step, hand, palm or elbow */
static unsigned char sProbeSeen[4][2];
static float sMapProjection[16], sMap[4];
static int sMapKnown;

static int labHandleIndex(int param)
{
    int i;
    for (i = 0; i < POSE_LAB_HANDLES; i++) {
        if (sHandles[i].param == param) return i;
    }
    return -1;
}

int portPoseLabHandleParam(int index)
{
    return index >= 0 && index < POSE_LAB_HANDLES ? sHandles[index].param : -1;
}

int portPoseLabHandle(void) { return sHandle; }
void portPoseLabHandleSet(int param) { sHandle = labHandleIndex(param) >= 0 ? param : -1; }

int portPoseLabProbeBegin(int item, int step)
{
    LabFigure *figure = step > 0 ? labFigure(item, sHandle) : NULL;
    if (!portPoseLabActive() || item != sView.item || step < 0 || step > 3) return 0;
    if (step > 0 && (labHandleIndex(sHandle) < 0 || figure == NULL || !figure->known)) return 0;
    sProbeSeen[step][0] = sProbeSeen[step][1] = 0;
    sProbeStep = step;
    sProbeFigure = figure;
    if (figure != NULL) {
        int i;
        sProbeSaved = *figure;
        for (i = 0; i < 3; i++) figure->value[i] = figure->changed ? figure->value[i] : figure->base[i];
        figure->value[step - 1] += 1.0f;
        figure->changed = 1;
    }
    return 1;
}

void portPoseLabProbeEnd(void)
{
    if (sProbeFigure != NULL) *sProbeFigure = sProbeSaved;
    sProbeFigure = NULL;
    sProbeStep = -1;
}

int portPoseLabProbePose(int hand, const float *palm, const float *elbow)
{
    if (sProbeStep < 0) return 0;
    if (hand == 0 || hand == 1) {
        memcpy(sProbePoints[sProbeStep][hand][0], palm, sizeof(float) * 3);
        memcpy(sProbePoints[sProbeStep][hand][1], elbow, sizeof(float) * 3);
        sProbeSeen[sProbeStep][hand] = 1;
    }
    return 1;
}

void portPoseLabScreenMap(const float *projection, float ax, float bx, float ay, float by)
{
    memcpy(sMapProjection, projection, sizeof(sMapProjection));
    sMap[0] = ax; sMap[1] = bx; sMap[2] = ay; sMap[3] = by;
    sMapKnown = 1;
}

int portPoseLabScreenPoint(const float *point, float *xy)
{
    const float *p = sMapProjection;
    const float x = point[0] * p[0] + point[1] * p[4] + point[2] * p[8] + p[12];
    const float y = point[0] * p[1] + point[1] * p[5] + point[2] * p[9] + p[13];
    const float w = point[0] * p[3] + point[1] * p[7] + point[2] * p[11] + p[15];
    if (!sMapKnown || w <= 0.0001f) return 0;
    xy[0] = sMap[0] * x / w + sMap[1];
    xy[1] = sMap[2] * y / w + sMap[3];
    return 1;
}

int portPoseLabAnchor(int hand, int elbow, float *xy)
{
    if (hand < 0 || hand > 1 || !sProbeSeen[0][hand]) return 0;
    return portPoseLabScreenPoint(sProbePoints[0][hand][elbow != 0], xy);
}

int portPoseLabHandleGizmo(float *origin, float axes[3][2])
{
    const int index = labHandleIndex(sHandle);
    int step;
    if (index < 0 || !portPoseLabAnchor(sHandles[index].hand, sHandles[index].elbow, origin)) return 0;
    for (step = 1; step <= 3; step++) {
        float moved[2];
        if (!sProbeSeen[step][sHandles[index].hand]
            || !portPoseLabScreenPoint(sProbePoints[step][sHandles[index].hand][sHandles[index].elbow], moved)) return 0;
        axes[step - 1][0] = moved[0] - origin[0];
        axes[step - 1][1] = moved[1] - origin[1];
    }
    return 1;
}

/* Pictures. */
extern int ge_shot_force; /* gfx_sdl2.cpp: capture the next frame */
static int sShotPending;
static int sShotSerial;

void portPoseLabShotRequest(void)
{
    sShotPending = 1;
    ge_shot_force = 1;
}

void portPoseLabShotName(char *name, int size)
{
    LabGun *gun;
    const PortPoseLabItem *item = portPoseLabItemById(sView.item);
    FILE *taken;
    if (!sShotPending || item == NULL || size <= 0) return;
    sShotPending = 0;
    do { /* never over a picture from an earlier run */
        snprintf(name, (size_t)size, "pose_%s_b%03d_%s%s_%03d.bmp", item->enumName,
                 (int)(sView.blend * 100.0f + 0.5f), sView.hipArms ? "hiparms" : "plain",
                 sView.orbit ? "_orbit" : "", ++sShotSerial);
        taken = fopen(name, "rb");
        if (taken != NULL) fclose(taken);
    } while (taken != NULL);
    gun = &sGuns[labIndex(sView.item)];
    if (gun->shotCount == LAB_SHOTS) {
        memmove(gun->shots[0], gun->shots[1], sizeof(gun->shots[0]) * (LAB_SHOTS - 1));
        gun->shotCount--;
    }
    snprintf(gun->shots[gun->shotCount++], LAB_SHOT_NAME, "%s", name);
}

int portPoseLabShotCount(int item)
{
    const int index = labIndex(item);
    return index < 0 ? 0 : sGuns[index].shotCount;
}

const char *portPoseLabShotAt(int item, int index)
{
    const int gun = labIndex(item);
    if (gun < 0 || index < 0 || index >= sGuns[gun].shotCount) return NULL;
    return sGuns[gun].shots[index];
}

/* A raise in five pictures. Each blend is held for LAB_SETTLE_TICKS so the
 * frame captured is one the fixture drew at that blend. */
static int sRaiseStep = -1;
static int sRaiseWait;
static float sRaiseRestore;

void portPoseLabCaptureRaise(void)
{
    if (sRaiseStep >= 0) return;
    sRaiseRestore = sView.blend;
    sRaiseStep = 0;
    sRaiseWait = 0;
}

int portPoseLabCaptureBusy(void)
{
    return sRaiseStep >= 0;
}

int portPoseLabSceneShift(int width, int height)
{
    const int frame = height * 4 / 3;
    if (!portPoseLabActive() || sShotPending || sRaiseStep >= 0 || height <= 0 || width <= frame) return 0;
    return (width - frame) / 2;
}

void portPoseLabTick(void)
{
    if (sRaiseStep < 0) return;
    if (sShotPending) return; /* hold this blend until its picture is taken */
    if (sRaiseStep == 5) {
        sView.blend = sRaiseRestore;
        sRaiseStep = -1;
        return;
    }
    sView.blend = (float)sRaiseStep * 0.25f;
    if (++sRaiseWait < LAB_SETTLE_TICKS) return;
    portPoseLabShotRequest();
    sRaiseWait = 0;
    sRaiseStep++;
}
