/* port_grip_memo.c - FORK-075: Hip-Fire Arms without rebuilding what is the
 * same every frame.
 *
 * portWardrobeBuildGrip built both generated long-gun arms from nothing each
 * frame, 0.35 ms of the game thread on the owner's laptop. Most of it, the
 * arm's fit to the closed PP7 hand, each point's place on the native forearm,
 * the wrist seam's corners and each wrist point's skin triangle, depends on
 * the wardrobe and the point alone, never on where the gun is. This keeps
 * those results per arm (cuff, Bond and side), in the order a build asks for
 * them, and hands one back only when its key, the exact bytes of the input,
 * matches. Anything else, such as the watch's turning hands, is worked out
 * again and kept in its place, so the arm drawn is the same, bit for bit.
 *
 * GE_GRIP_MEMO=0 turns it off, GE_GRIP_MEMO=log prints its hits now and then,
 * and GE_GRIP_MEMO_CHECK=1 works everything out again and counts every kept
 * value that differs ("ge: grip memo:" lines).
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port_grip_memo.h"
#include "port_console.h"

/* PERF(FORK-130): 8 until the pistol arms were kept too. Four players' two
 * long-gun arms and two pistol arms each, and room for a change of gun. By
 * its count of kept values a long-gun arm holds about 140 KB and a pistol
 * arm about 20 KB (an estimate: about 70 bytes a value with its place and
 * the allocator's header). */
#define MEMO_SLOTS 24
#define MEMO_MAX_ENTRIES 8192 /* a build asks for under 2,000 of a kind */
#define MEMO_LOG_BUILDS 1200
enum { MEMO_UNREAD = -1, MEMO_OFF, MEMO_ON, MEMO_CHECK };

typedef struct { u8 *data; s32 keySize, valueSize, capacity; } MemoEntry;
typedef struct { MemoEntry *entries; s32 count, allocated, next; } MemoKind;
struct PortGripMemo {
    s32 used, cuff, bond, left;
    u32 age;
    u8 *state; /* PERF(FORK-130): portGripMemoUnder's bytes */
    s32 stateSize;
    MemoKind kinds[PORT_GRIP_KINDS];
};

static PortGripMemo sSlots[MEMO_SLOTS];
static s32 sMode = MEMO_UNREAD, sLog;
static u32 sClock, sBuilds, sHits, sMisses, sChecked, sMismatches;

/* The game builds with -ffreestanding, where every memcmp and memcpy is a call
 * into the C library: at a few hundred small keys a frame those calls were
 * most of the memo's cost. Keys and values are whole 32-bit words, so they
 * are compared and copied a word at a time here. */
static s32 memoSame(const void *a, const void *b, s32 size)
{
    const u32 *x = a, *y = b;
    s32 i;
    if ((size | (uintptr_t)a | (uintptr_t)b) & 3) return !memcmp(a, b, size);
    for (i = 0; i < size/4; i++) if (x[i] != y[i]) return FALSE;
    return TRUE;
}

static void memoCopy(void *to, const void *from, s32 size)
{
    u32 *x = to;
    const u32 *y = from;
    s32 i;
    if (size > 64 || ((size | (uintptr_t)to | (uintptr_t)from) & 3)) { memcpy(to, from, size); return; }
    for (i = 0; i < size/4; i++) x[i] = y[i];
}

static void memoForgetKinds(PortGripMemo *memo)
{
    s32 kind, i;
    for (kind = 0; kind < PORT_GRIP_KINDS; kind++) {
        MemoKind *k = &memo->kinds[kind];
        for (i = 0; i < k->count; i++) free(k->entries[i].data);
        free(k->entries);
        memset(k, 0, sizeof(*k));
    }
}

static void memoForget(PortGripMemo *memo)
{
    memoForgetKinds(memo);
    free(memo->state);
    memset(memo, 0, sizeof(*memo));
}

void portGripMemoReset(s32 mode)
{
    s32 i;
    for (i = 0; i < MEMO_SLOTS; i++) memoForget(&sSlots[i]);
    sMode = mode;
    sClock = sBuilds = sHits = sMisses = sChecked = sMismatches = 0;
}

void portGripMemoChecked(u32 *checked, u32 *mismatches)
{
    *checked = sChecked;
    *mismatches = sMismatches;
}

static s32 memoMode(void)
{
    if (sMode == MEMO_UNREAD) {
        const char *memo = getenv("GE_GRIP_MEMO"), *check = getenv("GE_GRIP_MEMO_CHECK");
        sMode = memo && !strcmp(memo, "0") ? MEMO_OFF : MEMO_ON;
        if (sMode == MEMO_ON && check && *check && strcmp(check, "0")) sMode = MEMO_CHECK;
        sLog = sMode == MEMO_CHECK || (memo && !strcmp(memo, "log"));
    }
    return sMode;
}

static void memoReport(void)
{
    if (!sLog || ++sBuilds % MEMO_LOG_BUILDS) return;
    portConLogf("ge: grip memo: builds=%u hits=%u misses=%u checked=%u mismatches=%u\n",
        sBuilds, sHits, sMisses, sChecked, sMismatches);
}

PortGripMemo *portGripMemoBegin(s32 cuff, s32 bond, s32 left)
{
    PortGripMemo *memo = NULL;
    s32 i, kind;
    if (memoMode() == MEMO_OFF) return NULL;
    memoReport();
    for (i = 0; i < MEMO_SLOTS && !memo; i++) {
        PortGripMemo *slot = &sSlots[i];
        if (slot->used && slot->cuff == cuff && slot->bond == bond && slot->left == left) memo = slot;
    }
    if (!memo) {
        /* A free slot, else the one used longest ago. */
        memo = &sSlots[0];
        for (i = 0; i < MEMO_SLOTS; i++) {
            if (!sSlots[i].used) { memo = &sSlots[i]; break; }
            if (sSlots[i].age < memo->age) memo = &sSlots[i];
        }
        memoForget(memo);
        memo->used = TRUE; memo->cuff = cuff; memo->bond = bond; memo->left = left;
    }
    memo->age = ++sClock;
    for (kind = 0; kind < PORT_GRIP_KINDS; kind++) memo->kinds[kind].next = 0;
    return memo;
}

void portGripMemoUnder(PortGripMemo *memo, const void *state, s32 size)
{
    u8 *kept;
    if (!memo || (memo->state && memo->stateSize == size && memoSame(memo->state, state, size))) return;
    memoForgetKinds(memo);
    kept = realloc(memo->state, size);
    if (!kept) { free(memo->state); memo->state = NULL; memo->stateSize = 0; return; } /* forgets again next time */
    memcpy(kept, state, size);
    memo->state = kept; memo->stateSize = size;
}

s32 portGripMemoGet(PortGripMemo *memo, s32 kind, const void *key, s32 keySize, void *value, s32 capacity)
{
    MemoKind *k;
    MemoEntry *entry;
    s32 index;
    if (!memo) return -1;
    k = &memo->kinds[kind];
    index = k->next++;
    entry = index < k->count ? &k->entries[index] : NULL;
    if (!entry || entry->keySize != keySize || !memoSame(entry->data, key, keySize)
        || entry->valueSize > capacity) {
        ++sMisses;
        return -1;
    }
    if (sMode == MEMO_CHECK) return -1; /* worked out again; Put compares */
    memoCopy(value, entry->data + keySize, entry->valueSize);
    ++sHits;
    return entry->valueSize;
}

static MemoEntry *memoPlace(MemoKind *k, s32 index)
{
    if (index < 0 || index >= MEMO_MAX_ENTRIES) return NULL;
    if (index >= k->allocated) {
        s32 allocated = k->allocated ? k->allocated*2 : 256;
        MemoEntry *grown;
        while (allocated <= index) allocated *= 2;
        grown = realloc(k->entries, allocated*sizeof(*grown));
        if (!grown) return NULL;
        k->entries = grown; k->allocated = allocated;
    }
    while (k->count <= index) memset(&k->entries[k->count++], 0, sizeof(MemoEntry));
    return &k->entries[index];
}

void portGripMemoPut(PortGripMemo *memo, s32 kind, const void *key, s32 keySize, const void *value, s32 size)
{
    MemoEntry *entry;
    if (!memo || !(entry = memoPlace(&memo->kinds[kind], memo->kinds[kind].next-1))) return;
    if (sMode == MEMO_CHECK && entry->keySize == keySize && memoSame(entry->data, key, keySize)) {
        ++sChecked;
        if (entry->valueSize != size || !memoSame(entry->data + keySize, value, size)) {
            if (sMismatches++ < 8) portConLogf("ge: grip memo: mismatch kind=%d index=%d\n",
                kind, memo->kinds[kind].next-1);
        }
    }
    if (entry->capacity < keySize + size) {
        u8 *grown = realloc(entry->data, keySize + size);
        if (!grown) { entry->keySize = 0; return; }
        entry->data = grown; entry->capacity = keySize + size;
    }
    memoCopy(entry->data, key, keySize);
    memoCopy(entry->data + keySize, value, size);
    entry->keySize = keySize; entry->valueSize = size;
}
