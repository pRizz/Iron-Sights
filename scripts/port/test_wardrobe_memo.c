/* FORK-130: a pistol arm built from the memo is the same, byte for byte, as
 * one worked out. Part of test_wardrobe.c, which includes it after its arena. */
static void testPistolArmMemo(ModelRenderData *renderdata, ModelNode *node, Gfx *output)
{
    ModelRoData_DisplayListRecord stockHand;
    static u8 fresh[sizeof(arena.bytes)]; static Gfx freshOutput[32]; s32 size=0,pass,hand;
    u32 checked,mismatches;
    for (hand=GUNRIGHT;hand<=GUNLEFT;hand++) for (pass=0;pass<3;pass++) { /* worked out, kept, handed back */
        if (pass<2) portGripMemoReset(pass);
        reset(); memset(arena.bytes,0,sizeof(arena.bytes)); memset(output,0,sizeof(freshOutput)); renderdata->gdl=output;
        portWardrobeBeginHand(ITEM_WPPK,hand);
        assert(portWardrobeRenderNode(renderdata,node,&stockHand)==PORT_WARDROBE_NATIVE_HAND);
        assert(used>0 && renderdata->gdl<=output+32);
        if (!pass) { size=used; memcpy(fresh,arena.bytes,size); memcpy(freshOutput,output,sizeof(freshOutput)); }
        else assert(used==size && !memcmp(fresh,arena.bytes,size) && !memcmp(freshOutput,output,sizeof(freshOutput)));
    }
    portGripMemoReset(2); /* and the check mode finds every kept value as worked out */
    for (pass=0;pass<2;pass++) {
        reset(); renderdata->gdl=output; portWardrobeBeginHand(ITEM_WPPK,GUNLEFT);
        assert(portWardrobeRenderNode(renderdata,node,&stockHand)==PORT_WARDROBE_NATIVE_HAND);
    }
    portGripMemoChecked(&checked,&mismatches); assert(checked>0 && !mismatches);
    portGripMemoReset(1); portWardrobeEnd();
}
