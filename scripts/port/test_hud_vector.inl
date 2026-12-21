/* Included by test_hud.c: the HUD vector and hit marker commands' words
 * (G_HUD_VECTOR_EXT, phVector; G_HITMARKER_EXT, phHitMarker). At 64 bits a Gfx word is 8 bytes; each of the three commands
 * after the opcode carries one float in the low half of each word, and the
 * upper half must be zero, not what the display-list buffer held before
 * (LP64-005 Task 11). */

/* The test's only stub: a list with room for any command. */
s32 dynGetFreeGfx2(Gfx *gdl) { (void) gdl; return 0x10000; }

static void testHudVectorWholeWords(void)
{
    /* Arrange: a buffer whose every byte is set, as a reused list would be. */
    Gfx list[8];
    const f32 expected[6] = {12.5f, -3.0f, 2.0f, 0.75f, 1.5f, 0.0f};
    Gfx *end;
    s32 i;
    memset(list, 0xa5, sizeof(list));
    /* Act */
    end = portHudReticleDashed(list, 12.5f, -3.0f, 2.0f, 0.75f, 0x11223344u, 1.5f);
    /* Assert: four commands; the opcode word, then whole words holding each float. */
    assert(end == list + 4);
    assert(list[0].words.w0 == (((uintptr_t) 0x4e << 24) | 8));
    assert(list[0].words.w1 == 0x11223344u);
    for (i = 0; i < 6; i++) {
        const uintptr_t word = i % 2 ? list[1 + i / 2].words.w1 : list[1 + i / 2].words.w0;
        u32 bits;
        memcpy(&bits, &expected[i], sizeof(bits));
        if (word != bits) {
            fprintf(stderr, "test_hud: vector word %d is %#llx, expected %#x\n", i,
                    (unsigned long long) word, bits);
            abort();
        }
    }
}

/* The ring target's command carries its arms' two end styles and its weight
 * (FORK-010) where the dashed cross carries a march phase: the inner style plus
 * three times the outer one, then the stroke weight. The cross carries no ends
 * and its own weight. Called with the inner ends round (1), the outer ends
 * pointed (2), the ring's weight at 150 and the cross's at 50. */
static void testHudRingEndWords(void)
{
    /* Arrange */
    Gfx list[8];
    f32 ends[2];
    u32 bits[2];
    Gfx *end;
    memset(list, 0xa5, sizeof(list));
    /* Act: the ring, then the plain cross after it */
    end = portHudReticle(list, 1.0f, 2.0f, 1.0f, 1.0f, 0xff3a32dcu, TRUE);
    end = portHudReticle(end, 1.0f, 2.0f, 1.0f, 1.0f, 0xff3a32dcu, FALSE);
    /* Assert: shape 2 with its ends and weight in the third float pair; shape 1 with its weight */
    assert(end == list + 8);
    assert(list[0].words.w0 == (((uintptr_t) 0x4e << 24) | 2));
    bits[0] = (u32) list[3].words.w0; bits[1] = (u32) list[3].words.w1;
    memcpy(ends, bits, sizeof(ends));
    assert(ends[0] == 16.0f && ends[1] == 1.5f);   /* round inside, pointed outside, shaded: 1 + 3*2 + 9 */
    assert(list[3].words.w0 == bits[0] && list[3].words.w1 == bits[1]);   /* whole words at 64 bits */
    assert(list[4].words.w0 == (((uintptr_t) 0x4e << 24) | 1));
    bits[0] = (u32) list[7].words.w0; bits[1] = (u32) list[7].words.w1;
    memcpy(ends, bits, sizeof(ends));
    assert(ends[0] == 9.0f && ends[1] == 0.5f);    /* the cross has no end styles; its shading is the nine */
    /* Visual Reticle Shading off: the nine is gone from both */
    assert(portHudOptionSet("reticle_shading", PORT_RETICLE_SHADING_OFF) && portReticleDrawCode(TRUE) == 7.0f);
    assert(portReticleDrawCode(FALSE) == 0.0f);
    assert(portHudOptionSet("reticle_shading", 7) && portReticleShading() == PORT_RETICLE_SHADING_DEFAULT);
}

/* Visual Reticle Inner Ends, Outer Ends (FORK-010): pointed by the centre and
 * flat outside by default; a style midas.ini cannot name is the default. */
static void testHudReticleEnds(void)
{
    s32 value = -1;
    assert(portHudOptionGet("reticle_inner_ends", &value) && value == PORT_RETICLE_END_POINTED);
    assert(portHudOptionGet("reticle_outer_ends", &value) && value == PORT_RETICLE_END_FLAT);
    assert(portHudOptionSet("reticle_inner_ends", PORT_RETICLE_END_ROUND) && portReticleEnd(0) == PORT_RETICLE_END_ROUND);
    assert(portHudOptionSet("reticle_outer_ends", PORT_RETICLE_END_POINTED) && portReticleEnd(1) == PORT_RETICLE_END_POINTED);
    assert(portReticleEnd(0) == PORT_RETICLE_END_ROUND);   /* one row leaves the other alone */
    /* Visual Reticle Weight: Medium by default; a value between two steps takes the nearer */
    assert(portHudOptionGet("reticle_weight", &value) && value == PORT_RETICLE_WEIGHT_DEFAULT);
    assert(portHudOptionSet("reticle_weight", 60) && portReticleWeight() == 67);
    assert(portHudOptionSet("reticle_weight", -5) && portReticleWeight() == 30);
    assert(portHudOptionSet("reticle_weight", 999) && portReticleWeight() == 200);
    assert(portHudOptionSet("reticle_weight", 150) && portReticleWeightUnits() == 1.5f);
    /* Always Crosshair Weight: its own value in the same steps, Medium by default */
    assert(portHudOptionGet("always_crosshair_weight", &value) && value == PORT_CROSSHAIR_WEIGHT_DEFAULT);
    assert(PORT_CROSSHAIR_WEIGHT_DEFAULT == 67);
    assert(portHudOptionSet("always_crosshair_weight", 45) && portCrosshairWeight() == 50);
    assert(portReticleWeight() == 150);
    assert(portHudOptionGet("reticle_shading", &value) && value == PORT_RETICLE_SHADING_ORIGINAL);
    testHudRingEndWords();
    assert(portHudOptionSet("reticle_weight", PORT_RETICLE_WEIGHT_DEFAULT));
    assert(portHudOptionSet("always_crosshair_weight", PORT_CROSSHAIR_WEIGHT_DEFAULT));
    assert(portHudOptionSet("reticle_inner_ends", 3) && portReticleEnd(0) == PORT_RETICLE_INNER_DEFAULT);
    assert(portHudOptionSet("reticle_outer_ends", -1) && portReticleEnd(1) == PORT_RETICLE_OUTER_DEFAULT);
}

#if IS_64_BIT
/* phHitMarker exists only at 64 bits; the 32-bit build writes the command inline. */
static void testHitMarkerWholeWords(void)
{
    /* Arrange: a buffer whose every byte is set, as a reused list would be. */
    Gfx list[4];
    const f32 expected[2] = {160.25f, -7.5f};
    u32 bits[2];
    Gfx *end;
    memset(list, 0xa5, sizeof(list));
    memcpy(bits, expected, sizeof(bits));
    /* Act */
    end = phHitMarker(list, expected[0], expected[1], 0xf1f5f9ffu);
    /* Assert: two commands; the opcode word, then whole words holding x and y. */
    assert(end == list + 2);
    assert(list[0].words.w0 == ((uintptr_t) 0x4d << 24));
    assert(list[0].words.w1 == 0xf1f5f9ffu);
    if (list[1].words.w0 != bits[0] || list[1].words.w1 != bits[1]) {
        fprintf(stderr, "test_hud: hit marker words are %#llx %#llx, expected %#x %#x\n",
                (unsigned long long) list[1].words.w0, (unsigned long long) list[1].words.w1,
                bits[0], bits[1]);
        abort();
    }
}
#endif
