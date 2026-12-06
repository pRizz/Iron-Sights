#ifndef PORT_POSE_LAB_H
#define PORT_POSE_LAB_H

/* Pose Lab (FORK-113): a development build (-DGE_POSE_LAB=ON, never shipped)
 * that shows the first-person gun, hands and arms on the review fixture and
 * lets the owner change the figures that place them while the game draws.
 *
 * The game keeps those figures in const tables. Each lookup passes what it
 * read through portPoseLabFilter, which remembers it as the game's own figure
 * and hands back the lab's, if the lab has one. An ordinary build compiles
 * none of this: the macros below expand to nothing, so its lookups return the
 * tables' figures as before.
 *
 * The lab's own code is tools/pose_lab/ (the guide is scripts/port/pose_lab.md). */

enum PortPoseLabParam {
    /* sAdsGrips, port/src/ads_hands.c: weapon-local grip centres */
    POSE_LAB_GRIP_TRIGGER,
    POSE_LAB_GRIP_SUPPORT,
    /* sAdsHipGrips, port/src/ads_hands.c: the support hand's hip fit */
    POSE_LAB_HIP_SUPPORT,
    POSE_LAB_HIP_CANT,
    POSE_LAB_HIP_ELBOW,
    POSE_LAB_HIP_BEHIND,
    POSE_LAB_HIP_TILT,
    POSE_LAB_HIP_GIRTH,
    POSE_LAB_HIP_WRIST_DEPTH,
    POSE_LAB_HIP_WRIST_WIDTH,
    /* adsArmScale and adsElbow, port/src/ads_hands.c: shared by gun class */
    POSE_LAB_ARM_SCALE,
    POSE_LAB_ELBOW_TRIGGER,
    POSE_LAB_ELBOW_SUPPORT,
    /* sAdsPoses and portAdsWeaponRoll, port/src/joy_port.c: the gun in ADS */
    POSE_LAB_SIGHT_HEIGHT,
    POSE_LAB_SIGHT_DISTANCE,
    POSE_LAB_SIGHT_PITCH,
    POSE_LAB_SIGHT_X,
    POSE_LAB_ROLL,
    POSE_LAB_PARAM_COUNT
};

#ifdef GE_POSE_LAB

#ifdef __cplusplus
extern "C" {
#endif

/* What the fixture shows. The panel writes it; the game reads it each tick. */
typedef struct {
    int item;      /* an ITEM_ id from the lab's gun list */
    int wardrobe;  /* 0 to 5, as portWardrobeCuff takes it */
    int hipArms;   /* Hip-Fire Arms (FORK-075) on for the fixture */
    int stock;     /* original models: no generated arms or replaced sleeves */
    float blend;   /* 0 at the hip to 1 at a settled ADS */
    /* The orbit camera. Off, the view is the player's and the game draws as
     * it does in play. On, the gun, hands and arms are turned about the gun
     * and every surface is depth tested, so what hides what is the geometry's
     * doing, not the draw order's. */
    int orbit;
    float yaw, pitch;   /* radians: about the view's up, then about its right */
    float distance;     /* view units the camera stands further back */
    float panX, panY;   /* view units the subject is moved right and up */
} PortPoseLabView;

typedef struct {
    int id;               /* ITEM_ id */
    const char *enumName; /* "ITEM_AK47": what the source and an export call it */
    const char *name;     /* "KF7": what the game calls it */
} PortPoseLabItem;

typedef struct {
    const char *key;    /* "hip.support": the name in an export */
    const char *label;  /* the panel's row */
    const char *group;  /* the panel's section */
    const char *source; /* where the game keeps the figure */
    const char *help;   /* what it does, for the panel and the export */
    int count;          /* 1 or 3 floats */
    int flag;           /* 1: a yes or no figure kept as 0 or 1 */
    float step;         /* the panel's drag speed */
} PortPoseLabParamInfo;

/* True in a lab build started with GE_POSE_LAB set. Without the variable a
 * lab build plays as the ordinary game and no filter changes anything. */
int portPoseLabActive(void);

/* The game's lookups: remember `values` as the game's own figure for `item`,
 * then replace them with the lab's if it has changed that figure. */
void portPoseLabFilter(int item, int param, float *values, int count);
/* The gun a lookup without an item argument belongs to (adsElbow). */
int portPoseLabContextItem(void);
/* Prime: run a gun's lookups once so the lab knows its figures before it draws. */
void portPoseLabPrimeBegin(int item);
void portPoseLabPrimeEnd(void);

PortPoseLabView *portPoseLabView(void);

/* The orbit camera's hooks in gunfire.c. On: the lab runs and its orbit is on.
 * Projection: 16 floats of the projection the weapon pass would use, with the
 * orbit put before it (the gun's origin in camera space, 3 floats, is the
 * pivot). The result is the lab's own storage, good until the next call; with
 * the orbit off it is `projection` itself. */
int portPoseLabOrbitOn(void);
const float *portPoseLabOrbitProjection(const float *projection, const float *pivot);
/* Back to the player's view. */
void portPoseLabOrbitReset(void);
/* The window pixels the lab moves the whole picture right (gfx_pc.cpp,
 * gfx_start_frame): half of what a window of this size has beside a 4:3, so
 * the review frame, the middle 4:3 of the picture, ends at the window's right
 * edge and the panel has a strip of twice this on the left. 0 when the lab
 * is off, the window is no wider than 4:3, or a picture is being taken:
 * pictures keep the frame in the middle. */
int portPoseLabSceneShift(int width, int height);

/* Drag handles. A handle is one of the six three-part figures that place a
 * generated hand: it sits on that hand's palm or elbow, and its three arrows
 * are the figure's own x, y and z as they come out on the screen. The lab
 * never works those directions out itself: each frame the gun pass runs the
 * game's own pose code again with the figure one unit further along each
 * part (a probe, which draws nothing) and notes where the palm and elbow
 * went, and the renderer says where the pass lands in the window. */
#define POSE_LAB_HANDLES 6
int portPoseLabHandleParam(int index); /* the figure of handle 0 to 5 */
int portPoseLabHandle(void);           /* the chosen figure, or -1 for none */
void portPoseLabHandleSet(int param);
/* The probes, from the gun pass (tools/pose_lab/ads_hands_lab.h). Begin
 * returns 0 when there is no step `step` to run: 0 is the pose as it is, 1 to
 * 3 the chosen handle's figure one unit along x, y and z. */
int portPoseLabProbeBegin(int item, int step);
void portPoseLabProbeEnd(void);
/* From the pose code, once a hand (0 support, 1 trigger): 1 while a probe
 * runs, which then skips the drawing; 0 in the pass that draws. */
int portPoseLabProbePose(int hand, const float *palm, const float *elbow);
/* From the renderer (gfx_pc.cpp, G_NOOP 0x6B): the gun pass's projection as
 * loaded, orbit and all, and the window fraction a clip position lands on:
 * x = ax * clip.x / clip.w + bx from the left, y = ay * clip.y / clip.w + by
 * from the top. */
void portPoseLabScreenMap(const float *projection, float ax, float bx, float ay, float by);
/* A camera-space point as a fraction of the window; 0 when it is behind the
 * eye or no pass has been drawn yet. */
int portPoseLabScreenPoint(const float *point, float *xy);
/* Where this frame's pose put a hand's palm (elbow 0) or elbow (1). */
int portPoseLabAnchor(int hand, int elbow, float *xy);
/* The chosen handle: where it sits, and for each part of its figure the
 * window fraction one unit of it moves the handle. 0 when there is none. */
int portPoseLabHandleGizmo(float *origin, float axes[3][2]);
/* The gun pass's hook (gunfire.c): marks the pass for the renderer and runs
 * the probes. Defined in ads_hands_lab.h, inside ads_hands.c. */
void *portAdsPoseLabHandles(void *gdl, int item, int hand, const float *gun);

int portPoseLabItemCount(void);
const PortPoseLabItem *portPoseLabItemAt(int index);
const PortPoseLabItem *portPoseLabItemById(int item);
const PortPoseLabItem *portPoseLabItemByEnum(const char *enumName);
const PortPoseLabParamInfo *portPoseLabParamInfo(int param);
int portPoseLabParamByKey(const char *key);

/* A figure is known once a lookup has passed it through the filter. */
int portPoseLabKnown(int item, int param);
int portPoseLabChanged(int item, int param);
int portPoseLabItemChanged(int item);
int portPoseLabAnyChanged(void);
const float *portPoseLabBase(int item, int param);
/* The lab's figure if changed, else the game's own. */
const float *portPoseLabValue(int item, int param);
/* Setting a figure to the game's own clears the change. */
void portPoseLabSet(int item, int param, const float *values);
void portPoseLabReset(int item, int param);
void portPoseLabResetItem(int item);
void portPoseLabResetAll(void);

/* The file the lab exports to and loads from: GE_POSE_LAB_FILE, or
 * pose-lab-export.json in the working folder. */
const char *portPoseLabFilePath(void);
/* tools/pose_lab/pose_lab_file.cpp. Each writes a one-line result to `message`
 * and returns whether it worked. Loading sets the file's changed figures and
 * leaves every other figure alone. */
int portPoseLabExport(const char *path, char *message, int size);
int portPoseLabLoad(const char *path, char *message, int size);

/* Screenshots the lab names itself. portPoseLabShotRequest asks for one of
 * the next frame; gfx_sdl2.cpp gives portPoseLabShotName the default name and
 * takes back the lab's. The panel is drawn after the capture, so it is never
 * in the picture. */
void portPoseLabShotRequest(void);
void portPoseLabShotName(char *name, int size);
/* A raise in five pictures: blends 0, 0.25, 0.5, 0.75 and 1. */
void portPoseLabCaptureRaise(void);
int portPoseLabCaptureBusy(void);
/* Once a game tick, from the fixture (joy_port.c). */
void portPoseLabTick(void);
/* The names of the pictures taken of `item` in this run, newest last. */
int portPoseLabShotCount(int item);
const char *portPoseLabShotAt(int item, int index);

/* tools/pose_lab/pose_lab_ui.cpp: the panel. The window's event loop and its
 * swap call these (an SDL_Event and the SDL_Window, as void pointers so that
 * C files need no SDL header). */
void portPoseLabUiEvent(const void *sdlEvent);
void portPoseLabUiFrame(void *sdlWindow);

#ifdef __cplusplus
}
#endif

#define PORT_POSE_LAB_F(item, param, pointer) portPoseLabFilter((item), (param), (pointer), 1)
#define PORT_POSE_LAB_V(item, param, pointer) portPoseLabFilter((item), (param), (pointer)->f, 3)
#define PORT_POSE_LAB_ORBIT_ON() portPoseLabOrbitOn()
#define PORT_POSE_LAB_ORBIT(projection, pivot) \
    ((const Mtxf *)portPoseLabOrbitProjection(&(projection)->m[0][0], (pivot)))
#define PORT_POSE_LAB_HANDLES(gdl, item, hand, gun) \
    ((Gfx *)portAdsPoseLabHandles((gdl), (item), (hand), &(gun)->m[0][0]))
/* In adsDrawHands's loop over the hands, once a hand's pose is made: a probe
 * keeps the pose and goes on to the next hand without building its mesh. It
 * is a statement holding a `continue`, so that an ordinary build, where it is
 * nothing, compiles the loop exactly as it did without it. */
#define PORT_POSE_LAB_PROBE(hand, pose) \
    if (portPoseLabProbePose((hand), (pose)->palm.f, (pose)->elbow.f)) continue
#define PORT_POSE_LAB_HIP(hip) adsPoseLabHip(hip)

#else

#define portPoseLabActive() 0
#define PORT_POSE_LAB_F(item, param, pointer) ((void)0)
#define PORT_POSE_LAB_V(item, param, pointer) ((void)0)
#define PORT_POSE_LAB_ORBIT_ON() 0
#define PORT_POSE_LAB_ORBIT(projection, pivot) (projection)
#define PORT_POSE_LAB_HANDLES(gdl, item, hand, gun) (gdl)
#define PORT_POSE_LAB_PROBE(hand, pose) ((void)0)
#define PORT_POSE_LAB_HIP(hip) ((void)0)

#endif

#endif
