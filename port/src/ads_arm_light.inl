/* Included by ads_hands.c (FORK-017): how the room lights the generated
 * long-gun hands and arms.
 *
 * The room shades them as it does the held gun (model.c's type-3 material
 * for PropType CHR+1): texture times shade, then a fog blend towards
 * tileColor's tint by its alpha, the floor's darkness. Its RGB is a tint,
 * not a brightness, so it does not scale the arms' light, which is full, as
 * the native pistol hands and the chop's forearm have. The caller returns to
 * 1-cycle after the draw. */
#define ADS_ARM_LIGHT 1.0f

static Gfx *adsArmRoomMaterial(Gfx *gdl, s32 opaque, const struct rgba_u8 *room)
{
    gDPSetCycleType(gdl++, G_CYC_2CYCLE);
    gDPSetTextureLOD(gdl++, G_TL_TILE);
    gDPSetFogColor(gdl++, room->r, room->g, room->b, room->a);
    gDPSetCombineMode(gdl++, G_CC_MODULATEIA, G_CC_PASS2);
    if (opaque) { gDPSetRenderMode(gdl++, G_RM_FOG_PRIM_A, G_RM_AA_ZB_OPA_SURF2); }
    else { gDPSetRenderMode(gdl++, G_RM_FOG_PRIM_A, G_RM_AA_ZB_XLU_INTER2); }
    return gdl;
}
