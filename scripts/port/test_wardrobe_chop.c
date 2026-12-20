/* FORK-017: the first-person chop's forearm takes the native hand's room
 * shading (fog-blended type 3) at full light in any room, as the pistols'
 * does; the unarmed icon keeps the tile-scaled 1-cycle light. Part of
 * test_wardrobe.c, which includes it after its fixture. The native node takes
 * the chop's shape here and the pistols' again on return. */
static void testChopShading(Vtx *nativeVertices,ModelNode *nativeNode,ModelRenderData *render,Gfx *output)
{
    ModelRoData_DisplayListRecord stockHand;
    Gfx fogged,plain; s32 view;
    gDPSetRenderMode(&fogged,G_RM_FOG_PRIM_A,G_RM_AA_OPA_SURF2);
    gDPSetRenderMode(&plain,G_RM_AA_OPA_SURF,G_RM_AA_OPA_SURF2);
    nativeVertices[1].v.ob[2]=50; nativeVertices[2].v.ob[2]=47;
    nativeVertices[5].v.ob[2]=nativeVertices[6].v.ob[2]=50;
    player.tileColor.r=player.tileColor.g=player.tileColor.b=0; /* a neutral room */
    for (view=0;view<2;view++) {
        s32 fog=0,flat=0; Gfx *command;
        reset(); player.bondtype=portWardrobeCuff(0); render->gdl=output;
        if (view) portWardrobeBeginHand(ITEM_FIST,GUNRIGHT); else portWardrobeBegin(ITEM_FIST);
        assert(portWardrobeRenderNode(render,nativeNode,&stockHand)==PORT_WARDROBE_DRAWN);
        for (command=output;command<render->gdl;command++) {
            if (!memcmp(command,&fogged,sizeof(Gfx))) fog++;
            if (!memcmp(command,&plain,sizeof(Gfx))) flat++;
        }
        assert(fog==view && flat==!view);
        assert(copied[0][0].v.cn[0]==(view ? 200 : (u8)(200*0.55f)));
        portWardrobeEnd();
    }
    player.tileColor.r=player.tileColor.g=player.tileColor.b=255;
    nativeVertices[1].v.ob[2]=0; nativeVertices[2].v.ob[2]=-3;
    nativeVertices[5].v.ob[2]=nativeVertices[6].v.ob[2]=0;
}
