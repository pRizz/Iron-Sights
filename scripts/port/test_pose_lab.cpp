/* Pose Lab (FORK-113): the figure store, the export file and the raise
 * pictures, without a ROM or a window. test_pose_lab.sh runs it twice: with
 * GE_POSE_LAB unset ("off") and set ("on"). */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "port_pose_lab.h"

extern "C" {
int ge_shot_force; /* gfx_sdl2.cpp's, in the game */
}

static int sFailures;

static void expect(bool condition, const char *what)
{
    if (condition) return;
    std::fprintf(stderr, "test_pose_lab: FAIL: %s\n", what);
    sFailures++;
}

/* Two floats as floats: on a 32-bit x87 build a float constant in an
 * expression keeps extra precision, so 1.1f there is not the stored 1.1f. */
static bool same(float left, float right)
{
    volatile float a = left, b = right;
    return a == b;
}

static std::string slurp(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

static bool has(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

static void spit(const char *path, const char *text)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
}

/* Without the variable a lab build is the ordinary game. */
static int off(void)
{
    const int kf7 = portPoseLabItemByEnum("ITEM_AK47")->id;
    float grip[3] = { 1.0f, 2.0f, 3.0f };
    const float other[3] = { 9.0f, 9.0f, 9.0f };
    expect(!portPoseLabActive(), "inactive without GE_POSE_LAB");
    portPoseLabSet(kf7, POSE_LAB_GRIP_SUPPORT, other);
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, grip, 3);
    expect(grip[0] == 1.0f && grip[1] == 2.0f && grip[2] == 3.0f, "an inactive lab changes no figure");
    const float projection[16] = { 2, 0, 0, 0, 0, 3, 0, 0, 0, 0, -1, -1, 0, 0, -20, 0 }, pivot[3] = { 1, 2, -30 };
    portPoseLabView()->orbit = 1;
    portPoseLabView()->yaw = 1.0f;
    expect(!portPoseLabOrbitOn() && portPoseLabOrbitProjection(projection, pivot) == projection, "an inactive lab turns no view");
    portPoseLabHandleSet(POSE_LAB_GRIP_SUPPORT);
    expect(!portPoseLabProbeBegin(kf7, 0) && !portPoseLabProbePose(0, grip, grip), "an inactive lab runs no probe");
    expect(!portPoseLabKnown(kf7, POSE_LAB_GRIP_SUPPORT), "an inactive lab records no figure");
    expect(portPoseLabSceneShift(1600, 900) == 0, "an inactive lab moves no picture");
    return sFailures;
}

static void store(int kf7)
{
    float grip[3] = { 1.1f, 0.5f, 30.0f };
    const float moved[3] = { 3.2f, -4.0f, 30.0f };
    float behind = 0.0f, scale = 1.0f;
    const float yes = 5.0f;
    expect(portPoseLabActive(), "active with GE_POSE_LAB=1");
    expect(portPoseLabItemCount() == 21, "21 guns");
    expect(portPoseLabParamByKey("hip.support") == POSE_LAB_HIP_SUPPORT, "a figure is found by its key");
    expect(portPoseLabParamByKey("nothing") == -1 && portPoseLabItemByEnum("ITEM_NONE") == nullptr, "unknown names find nothing");
    for (int param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        const PortPoseLabParamInfo *info = portPoseLabParamInfo(param);
        expect(info != nullptr && info->key != nullptr && info->source != nullptr && (info->count == 1 || info->count == 3),
               "every figure is described");
    }
    /* A lookup passes the game's own figure through unchanged and it is remembered. */
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, grip, 3);
    expect(same(grip[0], 1.1f) && same(grip[2], 30.0f), "an unchanged figure passes through");
    expect(portPoseLabKnown(kf7, POSE_LAB_GRIP_SUPPORT) && !portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT), "the figure is known, not changed");
    expect(portPoseLabBase(kf7, POSE_LAB_GRIP_SUPPORT)[2] == 30.0f, "its base is the game's");
    /* A changed figure replaces the lookup's; the base stays the game's. */
    portPoseLabSet(kf7, POSE_LAB_GRIP_SUPPORT, moved);
    grip[0] = 1.1f; grip[1] = 0.5f; grip[2] = 30.0f;
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, grip, 3);
    expect(same(grip[0], 3.2f) && same(grip[1], -4.0f) && same(grip[2], 30.0f), "a changed figure replaces the lookup's");
    expect(portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT) && portPoseLabItemChanged(kf7) && portPoseLabAnyChanged(), "the change is reported");
    expect(same(portPoseLabBase(kf7, POSE_LAB_GRIP_SUPPORT)[0], 1.1f), "the base is still the game's");
    /* Setting the game's own figure is no change. */
    portPoseLabFilter(kf7, POSE_LAB_ARM_SCALE, &scale, 1);
    portPoseLabSet(kf7, POSE_LAB_ARM_SCALE, &scale);
    expect(!portPoseLabChanged(kf7, POSE_LAB_ARM_SCALE), "setting the game's figure is no change");
    /* A yes or no figure is kept as 0 or 1. */
    portPoseLabFilter(kf7, POSE_LAB_HIP_BEHIND, &behind, 1);
    portPoseLabSet(kf7, POSE_LAB_HIP_BEHIND, &yes);
    expect(portPoseLabValue(kf7, POSE_LAB_HIP_BEHIND)[0] == 1.0f, "a flag is 0 or 1");
    portPoseLabReset(kf7, POSE_LAB_HIP_BEHIND);
    /* A lookup of the wrong size, or for a gun the lab does not list, is left alone. */
    grip[0] = 7.0f;
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, grip, 1);
    portPoseLabFilter(9999, POSE_LAB_GRIP_SUPPORT, grip, 3);
    expect(grip[0] == 7.0f, "a mismatched lookup is left alone");
    /* adsElbow has no item: it belongs to the gun shown, or the one being primed. */
    expect(portPoseLabContextItem() == portPoseLabView()->item, "a lookup without an item is the shown gun's");
    portPoseLabPrimeBegin(kf7 + 1);
    expect(portPoseLabContextItem() == kf7 + 1, "or the primed gun's");
    portPoseLabPrimeEnd();
}

static void file(int kf7)
{
    char message[256];
    const float moved[3] = { 3.2f, -4.0f, 30.0f };
    float sight[4] = { 4.65f, 33.6f, -0.045f, 0.0f };
    for (int i = 0; i < 4; i++) portPoseLabFilter(kf7, POSE_LAB_SIGHT_HEIGHT + i, &sight[i], 1);
    float trigger[3] = { -0.6f, -1.8f, -2.0f };
    portPoseLabFilter(kf7, POSE_LAB_GRIP_TRIGGER, trigger, 3);
    expect(portPoseLabExport("export.json", message, sizeof(message)) == 1, "the export is written");
    const std::string text = slurp("export.json");
    expect(has(text, "\"item\": \"ITEM_AK47\""), "the export names the gun as the source does");
    expect(has(text, "\"key\": \"grip.support\"") && has(text, "\"was\": [1.1, 0.5, 30], \"now\": [3.2, -4, 30]"),
           "the export gives the old and new figure in plain decimals");
    expect(has(text, "{ ITEM_AK47, { -0.6f, -1.8f, -2.0f }, { 3.2f, -4.0f, 30.0f } },"), "the export writes the table row as C");
    expect(has(text, "\"table\": \"sAdsGrips\", \"file\": \"port/src/ads_hands.c\", \"changed\": true"), "the changed row is marked");
    expect(has(text, "{ ITEM_AK47, 4.65f, 33.6f, -0.045f, 0.0f },") && has(text, "\"table\": \"sAdsPoses\", \"file\": \"port/src/joy_port.c\", \"changed\": false"),
           "an unchanged row is written and marked so");
    expect(!has(text, "\"table\": \"sAdsHipGrips\""), "a row with an unknown figure is left out");
    expect(!has(text, "ITEM_WPPK"), "a gun without a change is left out");
    /* Loading brings the changes back. */
    portPoseLabResetAll();
    expect(!portPoseLabAnyChanged(), "reset clears every change");
    expect(portPoseLabLoad("export.json", message, sizeof(message)) == 1 && has(message, "Loaded 1 figure"), "the export loads");
    expect(portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT)
        && std::memcmp(portPoseLabValue(kf7, POSE_LAB_GRIP_SUPPORT), moved, sizeof(moved)) == 0, "the loaded figure is the exported one");
    /* Once the game has the exported figure, to the thousandth a table row
     * is written to, loading leaves the figure the game's. */
    float taken[3] = { 3.2f, -4.0004f, 30.0f };
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, taken, 3);
    expect(portPoseLabLoad("export.json", message, sizeof(message)) == 1 && has(message, "Loaded 0 figures")
        && has(message, "1 already in the game") && !portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT),
           "an export the game already has changes nothing");
    /* An export made against other table figures still loads, and says so. */
    float newer[3] = { 1.1f, 0.5f, 28.0f };
    portPoseLabFilter(kf7, POSE_LAB_GRIP_SUPPORT, newer, 3);
    expect(portPoseLabLoad("export.json", message, sizeof(message)) == 1 && has(message, "1 exported against other game figures"),
           "a moved table is reported");
    /* What is not an export changes nothing. */
    portPoseLabResetAll();
    spit("bad.json", "{ \"guns\": 3 }");
    expect(portPoseLabLoad("bad.json", message, sizeof(message)) == 0 && has(message, "not a Pose Lab export"), "a wrong file is refused");
    expect(portPoseLabLoad("missing.json", message, sizeof(message)) == 0, "a missing file is refused");
    spit("odd.json", "{ \"guns\": [ { \"item\": \"ITEM_AK47\", \"changed\": [ { \"key\": \"grip.support\", \"now\": [1, 2] },"
                     " { \"key\": \"nothing\", \"now\": 1 }, { \"key\": \"hip.behind\", \"now\": true } ] }, { \"item\": \"ITEM_NONE\", \"changed\": [] } ] }");
    expect(portPoseLabLoad("odd.json", message, sizeof(message)) == 1 && has(message, "Loaded 1 figure") && has(message, "3 not understood"),
           "figures of the wrong shape or name are skipped");
    expect(!portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT) && portPoseLabValue(kf7, POSE_LAB_HIP_BEHIND)[0] == 1.0f, "and the rest is set");
    portPoseLabResetAll();
}

/* The raise: five pictures at blends 0 to 1, each held until its picture is
 * named, and the blend the owner had is put back. */
static void raise(int kf7)
{
    PortPoseLabView *view = portPoseLabView();
    char name[64];
    int shots = 0;
    view->item = kf7;
    view->blend = 0.4f;
    spit("pose_ITEM_AK47_b000_hiparms_001.bmp", "an earlier run's picture");
    portPoseLabCaptureRaise();
    expect(portPoseLabCaptureBusy(), "the raise is under way");
    for (int tick = 0; tick < 400 && portPoseLabCaptureBusy(); tick++) {
        portPoseLabTick();
        if (!ge_shot_force) continue;
        const float held = view->blend;
        portPoseLabTick(); /* a tick before the frame is captured moves nothing */
        expect(view->blend == held, "the blend holds until its picture is taken");
        expect(held == (float)shots * 0.25f, "the pictures are at blends 0, 0.25, 0.5, 0.75 and 1");
        expect(portPoseLabSceneShift(1600, 900) == 0, "a picture is taken with the review frame in the middle");
        std::snprintf(name, sizeof(name), "shot_00001.bmp");
        portPoseLabShotName(name, sizeof(name));
        ge_shot_force = 0;
        shots++;
    }
    expect(shots == 5 && !portPoseLabCaptureBusy(), "five pictures, then done");
    expect(portPoseLabSceneShift(1600, 900) == 200, "otherwise the picture moves right until the review frame meets the window's edge");
    expect(portPoseLabSceneShift(1200, 900) == 0 && portPoseLabSceneShift(1000, 900) == 0, "a window no wider than 4:3 moves nothing");
    expect(same(view->blend, 0.4f), "the owner's blend is put back");
    expect(portPoseLabShotCount(kf7) == 5, "the pictures are listed for the gun");
    expect(std::strcmp(portPoseLabShotAt(kf7, 0), "pose_ITEM_AK47_b000_hiparms_002.bmp") == 0, "a picture never takes an earlier one's name");
    expect(std::strcmp(portPoseLabShotAt(kf7, 4), "pose_ITEM_AK47_b100_hiparms_006.bmp") == 0, "a picture is named for its gun and blend");
    /* A screenshot the lab did not ask for keeps the game's name. */
    std::snprintf(name, sizeof(name), "shot_00002.bmp");
    portPoseLabShotName(name, sizeof(name));
    expect(std::strcmp(name, "shot_00002.bmp") == 0, "another screenshot keeps its name");
}

static bool near(float left, float right)
{
    const float difference = left - right;
    return difference < 0.0005f && difference > -0.0005f;
}

/* A camera-space point through the orbit: the result with an identity
 * "projection" is the orbit itself, which takes a row vector on its left. */
static void through(const float *matrix, const float *point, float *out)
{
    for (int column = 0; column < 4; column++) {
        out[column] = point[0] * matrix[column] + point[1] * matrix[4 + column] + point[2] * matrix[8 + column] + matrix[12 + column];
    }
}

/* The orbit camera: off it is the game's projection itself; on, it turns
 * about the pivot, steps back along the view and moves across it. */
static void orbit(int kf7)
{
    PortPoseLabView *view = portPoseLabView();
    const float identity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    const float projection[16] = { 2, 0, 0, 0, 0, 3, 0, 0, 0, 0, -1, -1, 0, 0, -20, 0 };
    const float pivot[3] = { 1.0f, -5.0f, -33.0f }, quarter = 1.5707963f;
    float out[4];
    char name[64];
    portPoseLabOrbitReset();
    expect(!portPoseLabOrbitOn() && portPoseLabOrbitProjection(projection, pivot) == projection, "off, the projection is the game's own");
    view->orbit = 1;
    const float *same_view = portPoseLabOrbitProjection(projection, pivot);
    bool unchanged = same_view != projection;
    for (int i = 0; i < 16; i++) unchanged = unchanged && near(same_view[i], projection[i]);
    expect(unchanged, "on and not yet turned, it draws the player's view");
    view->yaw = quarter;
    view->pitch = -0.4f;
    through(portPoseLabOrbitProjection(identity, pivot), pivot, out);
    expect(near(out[0], pivot[0]) && near(out[1], pivot[1]) && near(out[2], pivot[2]) && near(out[3], 1.0f), "the pivot stays where it is");
    view->pitch = 0.0f;
    const float right[3] = { pivot[0] + 2.0f, pivot[1], pivot[2] }, towards[3] = { pivot[0], pivot[1], pivot[2] + 2.0f };
    through(portPoseLabOrbitProjection(identity, pivot), right, out);
    expect(near(out[0], pivot[0]) && near(out[2], pivot[2] - 2.0f), "a quarter turn swings the subject's right side away");
    through(portPoseLabOrbitProjection(identity, pivot), towards, out);
    expect(near(out[0], pivot[0] + 2.0f) && near(out[2], pivot[2]), "and its near side to the right, as a drag to the right does");
    view->yaw = 0.0f;
    view->pitch = quarter;
    const float above[3] = { pivot[0], pivot[1] + 2.0f, pivot[2] };
    through(portPoseLabOrbitProjection(identity, pivot), above, out);
    expect(near(out[1], pivot[1]) && near(out[2], pivot[2] + 2.0f), "a quarter tilt turns its top to the camera");
    view->pitch = 0.0f;
    view->distance = 10.0f;
    view->panX = 3.0f;
    view->panY = -4.0f;
    through(portPoseLabOrbitProjection(identity, pivot), pivot, out);
    expect(near(out[0], pivot[0] + 3.0f) && near(out[1], pivot[1] - 4.0f) && near(out[2], pivot[2] - 10.0f), "stepping back and moving shift the subject");
    view->item = kf7;
    view->blend = 1.0f;
    portPoseLabShotRequest();
    std::snprintf(name, sizeof(name), "shot_00003.bmp");
    portPoseLabShotName(name, sizeof(name));
    ge_shot_force = 0;
    expect(has(name, "_b100_hiparms_orbit_"), "a picture from the orbit camera says so in its name");
    char message[256];
    expect(portPoseLabExport("orbit.json", message, sizeof(message)) == 1 && has(slurp("orbit.json"), "\"orbit\": true")
           && has(slurp("orbit.json"), "\"orbit_distance\": 10"), "the export records the view");
    portPoseLabOrbitReset();
    expect(!view->orbit && view->yaw == 0.0f && view->distance == 0.0f && view->panX == 0.0f, "reset is the player's view");
}

/* What the gun pass does for the handles, with a pose made up here: the
 * support palm is the support grip doubled and set 40 units ahead, and the
 * elbows do not move. Returns how many probes ran. */
static int probe_pass(int item)
{
    int step = 0;
    for (; portPoseLabProbeBegin(item, step); step++) {
        float support[3] = { 1.0f, 2.0f, 3.0f }, trigger[3] = { -1.0f, 0.0f, 0.0f };
        const float elbow[3] = { -20.0f, -28.0f, -12.0f };
        portPoseLabFilter(item, POSE_LAB_GRIP_SUPPORT, support, 3);
        portPoseLabFilter(item, POSE_LAB_GRIP_TRIGGER, trigger, 3);
        const float palm[3] = { support[0] * 2.0f, support[1] * 2.0f, support[2] * 2.0f - 40.0f };
        const float other[3] = { trigger[0], trigger[1], trigger[2] - 40.0f };
        expect(portPoseLabProbePose(0, palm, elbow) == 1 && portPoseLabProbePose(1, other, elbow) == 1, "a probe takes each hand's pose");
        portPoseLabProbeEnd();
    }
    return step;
}

/* The drag handles: probes that leave the figures as they found them, the
 * renderer's map from the gun pass to the window, and the arrows. */
static void handles(int kf7)
{
    /* clip.x = x, clip.y = y, clip.w = -z, onto a window whose centre is 0.5, 0.5 */
    const float projection[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0 };
    const float ahead[3] = { 4.0f, -8.0f, -40.0f }, behind[3] = { 0.0f, 0.0f, 5.0f }, set[3] = { 2.0f, 2.0f, 3.0f };
    float origin[2], axes[3][2], spot[2];
    portPoseLabResetAll();
    portPoseLabOrbitReset();
    portPoseLabHandleSet(-1);
    expect(!portPoseLabScreenPoint(ahead, spot), "nothing lands before a pass has been drawn");
    portPoseLabScreenMap(projection, 0.5f, 0.5f, -0.5f, 0.5f);
    expect(portPoseLabScreenPoint(ahead, spot) && near(spot[0], 0.55f) && near(spot[1], 0.6f), "a point lands where the renderer's map puts it");
    expect(!portPoseLabScreenPoint(behind, spot), "a point behind the eye lands nowhere");
    expect(!portPoseLabProbePose(0, ahead, ahead), "the pass that draws is not a probe");
    expect(probe_pass(kf7) == 1, "without a handle only the pose as it is is probed");
    expect(portPoseLabAnchor(0, 0, spot) && near(spot[0], 0.5f + 0.5f * 2.0f / 34.0f), "the palms and elbows are known from it");
    expect(!portPoseLabHandleGizmo(origin, axes), "and there are no arrows");
    portPoseLabHandleSet(POSE_LAB_ARM_SCALE);
    expect(portPoseLabHandle() == -1, "a one-part figure is no handle");
    portPoseLabHandleSet(POSE_LAB_GRIP_SUPPORT);
    expect(probe_pass(kf7) == 4, "a handle adds a probe along each part of its figure");
    expect(!portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT) && same(portPoseLabValue(kf7, POSE_LAB_GRIP_SUPPORT)[2], 3.0f),
           "a probe leaves an unchanged figure unchanged");
    expect(portPoseLabHandleGizmo(origin, axes), "the handle has its arrows");
    /* palm (2, 4, -34): one unit of x moves it 2 to the right, of y 2 up, and of z 2 nearer the eye */
    expect(near(origin[0], 0.5f + 0.5f * 2.0f / 34.0f) && near(origin[1], 0.5f - 0.5f * 4.0f / 34.0f), "which start at the palm");
    expect(near(axes[0][0], 0.5f * 2.0f / 34.0f) && near(axes[0][1], 0.0f), "x goes right");
    expect(near(axes[1][0], 0.0f) && near(axes[1][1], -0.5f * 2.0f / 34.0f), "y goes up the window");
    expect(near(axes[2][0], 0.5f * (2.0f / 32.0f - 2.0f / 34.0f)) && axes[2][1] < 0.0f, "z comes towards the eye, away from the centre");
    portPoseLabSet(kf7, POSE_LAB_GRIP_SUPPORT, set);
    expect(probe_pass(kf7) == 4 && portPoseLabChanged(kf7, POSE_LAB_GRIP_SUPPORT)
           && same(portPoseLabValue(kf7, POSE_LAB_GRIP_SUPPORT)[0], 2.0f), "a probe leaves a changed figure as the owner set it");
    expect(portPoseLabHandleGizmo(origin, axes) && near(origin[0], 0.5f + 0.5f * 4.0f / 34.0f), "and the arrows follow the figure");
    portPoseLabHandleSet(POSE_LAB_ELBOW_SUPPORT);
    expect(probe_pass(kf7) == 1, "a figure the gun never asked for has no probes");
    portPoseLabView()->item = portPoseLabItemByEnum("ITEM_WPPK")->id;
    expect(probe_pass(kf7) == 0, "nor has a gun the lab is not showing");
    portPoseLabView()->item = kf7;
    portPoseLabHandleSet(-1);
    portPoseLabResetAll();
}

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "off") == 0) return off() ? 1 : 0;
    const int kf7 = portPoseLabItemByEnum("ITEM_AK47")->id;
    store(kf7);
    file(kf7);
    raise(kf7);
    orbit(kf7);
    handles(kf7);
    return sFailures ? 1 : 0;
}
