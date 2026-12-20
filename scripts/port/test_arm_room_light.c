/* Included by test_ads.c: the long-gun arms take the room's shading as the
 * held gun does (FORK-017). The gun's type-3 material fog-blends towards
 * tileColor's tint by its alpha; the arms draw 2-cycle with the same fog
 * colour, at one light in every room, since the tint is not a brightness. */

static void testArmRoomLightCase(s32 opaque, struct rgba_u8 room)
{
    Gfx list[8], expected[8];
    Gfx *end = adsArmRoomMaterial(list, opaque, &room), *want = expected;
    gDPSetCycleType(want++, G_CYC_2CYCLE);
    gDPSetTextureLOD(want++, G_TL_TILE);
    gDPSetFogColor(want++, room.r, room.g, room.b, room.a);
    gDPSetCombineMode(want++, G_CC_MODULATEIA, G_CC_PASS2);
    if (opaque) { gDPSetRenderMode(want++, G_RM_FOG_PRIM_A, G_RM_AA_ZB_OPA_SURF2); }
    else { gDPSetRenderMode(want++, G_RM_FOG_PRIM_A, G_RM_AA_ZB_XLU_INTER2); }
    assert(end - list == want - expected);
    assert(memcmp(list, expected, (size_t)(end - list) * sizeof(Gfx)) == 0);
}

static void testArmRoomLight(void)
{
    /* Bunker 1's dark red floor, a neutral bright one, and an ADS fade. */
    testArmRoomLightCase(TRUE, (struct rgba_u8){ .r = 40, .g = 8, .b = 6, .a = 150 });
    testArmRoomLightCase(TRUE, (struct rgba_u8){ .r = 0, .g = 0, .b = 0, .a = 0 });
    testArmRoomLightCase(FALSE, (struct rgba_u8){ .r = 12, .g = 30, .b = 9, .a = 90 });
    /* Full light, as the native pistol hands have; the room's part is the fog. */
    assert(ADS_ARM_LIGHT == 1.0f);
}
