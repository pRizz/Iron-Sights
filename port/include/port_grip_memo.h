#ifndef PORT_GRIP_MEMO_H
#define PORT_GRIP_MEMO_H
/* FORK-075: the parts of a generated long-gun arm that come out the same every
 * frame, kept per arm and handed back only for the same input. See
 * port_grip_memo.c. */
#include <ultra64.h>

typedef struct PortGripMemo PortGripMemo;

/* What a grip build asks for: the fit, a point's place on the native forearm,
 * a wrist edge's seam corners and a point's sampled skin triangle. */
enum { PORT_GRIP_PREP, PORT_GRIP_POINT, PORT_GRIP_JOIN, PORT_GRIP_SURFACE, PORT_GRIP_KINDS };

/* The memo for one arm (cuff, Bond, side), its sequences restarted for a new
 * build; NULL when GE_GRIP_MEMO=0. The side is any number that tells the arm
 * from the others kept: the grip gives 0 or 1, the pistol arm its hand and
 * gun (port_native_arms.c). */
PortGripMemo *portGripMemoBegin(s32 cuff, s32 bond, s32 left);
/* PERF(FORK-130): what this arm's kept values were worked out under, beyond
 * their keys (the pistol arm's fit). The same bytes as last time keep them;
 * any other bytes forget them all first. */
void portGripMemoUnder(PortGripMemo *memo, const void *state, s32 size);
/* The value kept at this call's place in KIND's sequence, when it was kept
 * for exactly these key bytes: its size, copied to VALUE. -1 otherwise, and
 * always under GE_GRIP_MEMO_CHECK=1. Each call takes the next place. */
s32 portGripMemoGet(PortGripMemo *memo, s32 kind, const void *key, s32 keySize, void *value, s32 capacity);
/* Keeps a worked-out value at the place the last Get of KIND took. Under
 * GE_GRIP_MEMO_CHECK=1 it first compares it with the value kept there. */
void portGripMemoPut(PortGripMemo *memo, s32 kind, const void *key, s32 keySize, const void *value, s32 size);

/* Tests: forget every arm and set the mode (0 off, 1 on, 2 check). */
void portGripMemoReset(s32 mode);
/* Tests: values compared under the check, and how many differed. */
void portGripMemoChecked(u32 *checked, u32 *mismatches);
#endif
