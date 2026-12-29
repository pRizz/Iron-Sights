/* Layout checks behind the `stored` sites' verdicts (LP64-005 Task 3, batch 5;
 * the sites are in scripts/port/lp64_overlays_reviewed.txt, each `same` line
 * naming its assertion here by its message). Included by probe.c after
 * probe_overlays.h, whose IS_TYPE and POSITION_FIRST it uses, so it is built
 * at both pointer widths by scripts/port/test_abi_probe.sh. Each holds at both
 * widths. The position and fog assertions fail when a member is inserted
 * before the one they pin; the SWAP_WORD ones pin alignment, size and
 * adjacency instead (the first member 4-aligned and 2 bytes, the next ones
 * right after it, filling one word), so they fail when a member between them
 * or a change of size breaks that word, not on a shift of the whole group. */

/* objecthandler.c sub_GAME_7F06B29C reads an Op16 node's data as three floats. */
POSITION_FIRST(ModelNode_Op16Record, pos, coord3d);

/* gunfire.c gunUpdateAndFire reads a gun's slot 28, an interlink node, as six
 * floats: pos then pos2. */
_Static_assert(IS_TYPE(((ModelRoData_InterlinkageRecord *) 0)->pos, coord3d)
                   && IS_TYPE(((ModelRoData_InterlinkageRecord *) 0)->pos2, coord3d)
                   && offsetof(ModelRoData_InterlinkageRecord, pos2) == 3 * sizeof(f32)
                   && IS_TYPE(((ModelRoData_InterlinkageRecord *) 0)->Scale, f32)
                   && offsetof(ModelRoData_InterlinkageRecord, Scale) == 6 * sizeof(f32),
               "an interlink record is two positions and a scale, all floats");

/* proplvreset2's 64-bit branch swaps one 32-bit word through a u32 * at the
 * first member named; the members named after it must fill the rest of that
 * aligned word, in order. */
#define SWAP_WORD_MESSAGE "the setup words proplvreset2 swaps by member are 4 aligned bytes at both widths"
#define SWAP_WORD_OF2(type, a, b)                                                                        \
    _Static_assert(offsetof(type, a) % 4 == 0 && sizeof(((type *) 0)->a) == 2                           \
                       && offsetof(type, b) == offsetof(type, a) + 2 && sizeof(((type *) 0)->b) == 2,   \
                   SWAP_WORD_MESSAGE)
#define SWAP_WORD_OF3(type, a, b, c)                                                                     \
    _Static_assert(offsetof(type, a) % 4 == 0 && sizeof(((type *) 0)->a) == 2                           \
                       && offsetof(type, b) == offsetof(type, a) + 2 && sizeof(((type *) 0)->b) == 1    \
                       && offsetof(type, c) == offsetof(type, a) + 3 && sizeof(((type *) 0)->c) == 1,   \
                   SWAP_WORD_MESSAGE)
SWAP_WORD_OF2(GuardRecord, Preset, chrpreset1);
_Static_assert(offsetof(ObjectRecord, damage) % 4 == 0 && sizeof(((ObjectRecord *) 0)->damage) == 4, SWAP_WORD_MESSAGE);
SWAP_WORD_OF3(struct objective_entry, unkC, unkD, difficulty);
SWAP_WORD_OF2(struct objective_entry, reserved, text);
SWAP_WORD_OF2(struct watchMenuObjectiveText, reserved, text);
SWAP_WORD_OF3(GuardAttributeRecord, unk8, unkA, GrenadeProb);

/* bgfog.c portFogServeFromRom copies each record whole from the ROM's bytes
 * by sizeof and swaps it at fixed file offsets. */
_Static_assert(sizeof(EnvironmentRecord) == 92 && sizeof(EnvironmentFoglessRecord) == 56,
               "the fog tables' records are the ROM's 92 and 56 bytes at both widths");

/* initanitable.c's animation_table_ptrs1 and animation_table_ptrs2 are intptr_t arrays
 * (upstream 1.1.0's were s32; FORK-148, UPS-003): a slot holds an offset in the file
 * and, once loaded, the address of a struct ModelAnimation, which its readers cast.
 * portAnimHeadersConvert and port/src/animdata.c read and write each slot as an
 * intptr_t: a slot must hold a whole pointer at its alignment. */
_Static_assert(IS_TYPE(animation_table_ptrs2[0], intptr_t) && IS_TYPE(animation_table_ptrs1[0], intptr_t)
                   && sizeof(animation_table_ptrs2[0]) == sizeof(struct ModelAnimation *)
                   && _Alignof(struct ModelAnimation *) == _Alignof(intptr_t),
               "an animation table slot is an intptr_t of a pointer's size and alignment");
