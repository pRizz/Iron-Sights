/* FORK-075: the grip memo hands back a kept value only for the same arm, the
 * same place in a build's sequence and the same key bytes. ROM-free; run by
 * test_wardrobe.sh. */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include "../../port/src/port_grip_memo.c"

static s32 sLogged;
void portConLogf(const char *fmt, ...) { (void)fmt; ++sLogged; }
/* ultra64's assert reports through osSyncPrintf. */
void osSyncPrintf(const char *fmt, ...)
{
    va_list args; va_start(args, fmt); vfprintf(stderr, fmt, args); va_end(args); abort();
}

static s32 keep(PortGripMemo *memo, s32 kind, s32 key, s32 value)
{
    s32 got = 0, size = portGripMemoGet(memo, kind, &key, sizeof(key), &got, sizeof(got));
    if (size < 0) { portGripMemoPut(memo, kind, &key, sizeof(key), &value, sizeof(value)); return -1; }
    assert(size == sizeof(got));
    return got;
}

static void test_a_second_build_gets_back_what_the_first_kept(void)
{
    PortGripMemo *memo;
    portGripMemoReset(1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 10, 100) == -1 && keep(memo, PORT_GRIP_POINT, 11, 110) == -1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 10, 0) == 100 && keep(memo, PORT_GRIP_POINT, 11, 0) == 110);
}

static void test_another_key_at_a_place_is_worked_out_and_replaces_it(void)
{
    PortGripMemo *memo;
    portGripMemoReset(1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 10, 100) == -1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 12, 120) == -1); /* a turning clock hand */
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 12, 0) == 120);
}

static void test_kinds_keep_their_own_sequences(void)
{
    PortGripMemo *memo;
    portGripMemoReset(1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_POINT, 1, 5) == -1 && keep(memo, PORT_GRIP_JOIN, 1, 6) == -1);
    memo = portGripMemoBegin(1, 2, 0);
    assert(keep(memo, PORT_GRIP_JOIN, 1, 0) == 6 && keep(memo, PORT_GRIP_POINT, 1, 0) == 5);
}

static void test_an_empty_value_is_a_hit_and_a_large_one_grows_its_place(void)
{
    PortGripMemo *memo;
    s32 key = 3, big[8] = {1, 2, 3, 4, 5, 6, 7, 8}, out[8] = {0};
    portGripMemoReset(1);
    memo = portGripMemoBegin(1, 2, 1);
    assert(portGripMemoGet(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, sizeof(out)) == -1);
    portGripMemoPut(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, 0); /* no seam corners */
    memo = portGripMemoBegin(1, 2, 1);
    assert(portGripMemoGet(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, sizeof(out)) == 0);
    key = 4;
    memo = portGripMemoBegin(1, 2, 1);
    assert(portGripMemoGet(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, sizeof(out)) == -1);
    portGripMemoPut(memo, PORT_GRIP_JOIN, &key, sizeof(key), big, sizeof(big));
    memo = portGripMemoBegin(1, 2, 1);
    assert(portGripMemoGet(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, sizeof(s32)) == -1); /* too big */
    memo = portGripMemoBegin(1, 2, 1);
    assert(portGripMemoGet(memo, PORT_GRIP_JOIN, &key, sizeof(key), out, sizeof(out)) == sizeof(big));
    assert(!memcmp(out, big, sizeof(big)));
}

static void test_each_arm_has_its_own_memo_and_the_oldest_makes_room(void)
{
    s32 i;
    portGripMemoReset(1);
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 10) == -1);
    assert(keep(portGripMemoBegin(1, 2, 1), PORT_GRIP_POINT, 1, 11) == -1); /* the other side */
    assert(keep(portGripMemoBegin(1, 3, 0), PORT_GRIP_POINT, 1, 12) == -1); /* another Bond */
    for (i = 0; i < MEMO_SLOTS-3; i++) keep(portGripMemoBegin(20+i, 0, 0), PORT_GRIP_POINT, 1, i);
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 0) == 10); /* used again: newest */
    keep(portGripMemoBegin(99, 0, 0), PORT_GRIP_POINT, 1, 99); /* takes (1,2,1)'s room */
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 0) == 10);
    assert(keep(portGripMemoBegin(1, 3, 0), PORT_GRIP_POINT, 1, 0) == 12);
    keep(portGripMemoBegin(100, 0, 0), PORT_GRIP_POINT, 1, 100); /* takes (20,0,0)'s */
    assert(keep(portGripMemoBegin(20, 0, 0), PORT_GRIP_POINT, 1, 0) == -1);
    assert(keep(portGripMemoBegin(1, 2, 1), PORT_GRIP_POINT, 1, 0) == -1);
}

/* FORK-130: the pistol arm's fit */
static void test_values_are_kept_only_under_the_same_state(void)
{
    s32 fit[4] = {1, 2, 3, 4}, other[4] = {1, 2, 3, 5};
    PortGripMemo *memo;
    portGripMemoReset(1);
    memo = portGripMemoBegin(1, 2, 6);
    portGripMemoUnder(memo, fit, sizeof(fit));
    assert(keep(memo, PORT_GRIP_POINT, 1, 10) == -1 && keep(memo, PORT_GRIP_SURFACE, 1, 20) == -1);
    memo = portGripMemoBegin(1, 2, 6);
    portGripMemoUnder(memo, fit, sizeof(fit));
    assert(keep(memo, PORT_GRIP_POINT, 1, 0) == 10 && keep(memo, PORT_GRIP_SURFACE, 1, 0) == 20);
    memo = portGripMemoBegin(1, 2, 6);
    portGripMemoUnder(memo, other, sizeof(other)); /* another gun's fit: the same keys mean other values */
    assert(keep(memo, PORT_GRIP_POINT, 1, 11) == -1 && keep(memo, PORT_GRIP_SURFACE, 1, 21) == -1);
    memo = portGripMemoBegin(1, 2, 6);
    portGripMemoUnder(memo, other, sizeof(other));
    assert(keep(memo, PORT_GRIP_POINT, 1, 0) == 11 && keep(memo, PORT_GRIP_SURFACE, 1, 0) == 21);
    memo = portGripMemoBegin(1, 2, 6);
    portGripMemoUnder(memo, other, sizeof(other) - sizeof(s32)); /* a shorter state is another state */
    assert(keep(memo, PORT_GRIP_POINT, 1, 0) == -1);
    portGripMemoUnder(NULL, fit, sizeof(fit)); /* off: nothing to do */
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 30) == -1); /* an arm that never says: kept as before */
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 0) == 30);
}

static void test_off_keeps_nothing(void)
{
    s32 key = 1, value = 0;
    portGripMemoReset(0);
    assert(!portGripMemoBegin(1, 2, 0));
    assert(portGripMemoGet(NULL, PORT_GRIP_POINT, &key, sizeof(key), &value, sizeof(value)) == -1);
    portGripMemoPut(NULL, PORT_GRIP_POINT, &key, sizeof(key), &value, sizeof(value));
}

static void test_the_check_works_everything_out_and_counts_differences(void)
{
    u32 checked, mismatches;
    portGripMemoReset(2);
    sLogged = 0;
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 10) == -1);
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 10) == -1); /* never handed back */
    portGripMemoChecked(&checked, &mismatches);
    assert(checked == 1 && mismatches == 0 && sLogged == 0);
    assert(keep(portGripMemoBegin(1, 2, 0), PORT_GRIP_POINT, 1, 11) == -1);
    portGripMemoChecked(&checked, &mismatches);
    assert(checked == 2 && mismatches == 1 && sLogged == 1);
}

int main(void)
{
    test_a_second_build_gets_back_what_the_first_kept();
    test_another_key_at_a_place_is_worked_out_and_replaces_it();
    test_kinds_keep_their_own_sequences();
    test_an_empty_value_is_a_hit_and_a_large_one_grows_its_place();
    test_each_arm_has_its_own_memo_and_the_oldest_makes_room();
    test_values_are_kept_only_under_the_same_state();
    test_off_keeps_nothing();
    test_the_check_works_everything_out_and_counts_differences();
    portGripMemoReset(1);
    return 0;
}
