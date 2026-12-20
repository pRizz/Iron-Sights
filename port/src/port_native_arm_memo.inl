/* port_native_arm_memo.inl - FORK-130: the pistol arm's kept answers. Part of
 * port_native_arms.c, included after the questions it wraps; apart only for
 * that file's length. */
/* PERF(FORK-130): the pistol arm without working out again what is the same
 * every frame. portWardrobeRenderNode builds the generated forearm of each
 * native pistol hand from nothing each frame (0.07 to 0.13 ms of the game
 * thread solo and 0.24 with four players in the census), and two of the
 * questions it asks depend on the point asked about and the arm's fit alone:
 * each point's place on the native forearm (paNativePoint) and each wrist
 * point's skin triangle (paSurfaceSelect, which copies the whole fit for
 * every point). The FORK-075 memo keeps their answers: per arm (wardrobe,
 * hand and gun), in the order a build asks, handed back only for the same
 * key bytes under the same fit bytes (portGripMemoUnder); the watch's
 * turning hands are worked out again. A wrist edge's seam corners
 * (paWristJoin) are asked directly: kept, they cost what they cost worked
 * out (0.068 against 0.056 ms with four players), since most edges are
 * turned away at once. GE_ARM_MEMO=0 asks all three directly, as before;
 * GE_GRIP_MEMO=0 and GE_GRIP_MEMO_CHECK=1 act on this as they do on the grip.
 * The fit is compared up to its skin triangles in use (FORK-017, 2026-12-20). */
typedef struct { const NativeArmPose *pose; PortGripMemo *memo; } NativeMemo;
static void paMemoPoint(const coord3d *source,coord3d *target,s32 part,void *context)
{
    NativeMemo *arm=context; struct { coord3d point; s32 part; } key={*source,part};
    if (portGripMemoGet(arm->memo,PORT_GRIP_POINT,&key,sizeof(key),target,sizeof(*target))<0) {
        paNativePoint(source,target,part,(void *)arm->pose); portGripMemoPut(arm->memo,PORT_GRIP_POINT,&key,sizeof(key),target,sizeof(*target));
    }
}
static s32 paMemoJoin(const coord3d *a,const coord3d *b,PortArmJoinPoint *points,void *context)
{ return paWristJoin(a,b,points,(void *)((NativeMemo *)context)->pose); }
static void paMemoSurface(const coord3d *source,uintptr_t image,Vtx *vertex,f32 light,void *context)
{
    NativeMemo *arm=context; struct { uintptr_t image; coord3d point; } key={0}; struct { s32 index; f32 weights[3]; } found={0};
    key.image=image; key.point=*source; /* zeroed first: a 64-bit key has padding */
    if (portGripMemoGet(arm->memo,PORT_GRIP_SURFACE,&key,sizeof(key),&found,sizeof(found))<0) {
        found.index=paSurfaceSelect(source,image,arm->pose,found.weights); portGripMemoPut(arm->memo,PORT_GRIP_SURFACE,&key,sizeof(key),&found,sizeof(found));
    }
    paSurfaceApply(arm->pose,found.index,found.weights,vertex,light);
}
static s32 paMemoOn(void)
{
    static s32 on=-1;
    if (on<0) { const char *e=getenv("GE_ARM_MEMO"); on=!(e && e[0]=='0'); }
    return on;
}


/* The pistol arm's mesh: from the memo, or asking directly (GE_ARM_MEMO=0,
 * GE_GRIP_MEMO=0). POSE is the finished fit. */
static s32 paNativeBuild(PortArmMesh *native,const NativeArmPose *pose,s32 preserve,f32 light)
{
    s32 cuff=g_CurrentPlayer->bondtype,bond=fileGetBondForCurrentFolder();
    s32 parts=PORT_ARM_FOREARM|(paHand == GUNLEFT ? PORT_ARM_WATCH : 0)|(preserve ? PORT_ARM_NATIVE_SKIN : 0);
    NativeMemo memo={pose,NULL};
    if (paMemoOn()) { /* this hand's arm with this gun, kept under this fit */
        memo.memo=portGripMemoBegin(cuff,bond,2|(paHand==GUNLEFT)|(paItem<<2));
        /* the fit's bytes up to its skin triangles in use: the rest are
         * zero, and a chop's 128-triangle room doubled the whole compare */
        portGripMemoUnder(memo.memo,pose,(s32)(offsetof(NativeArmPose,skin)+pose->skinCount*sizeof(NativeSkinTriangle)));
    }
    if (memo.memo) return portArmMeshBuildJoinedSurface(native,cuff,bond,parts,paMemoPoint,&memo,light,255,
        pose->stitch ? paMemoJoin : NULL,preserve ? paMemoSurface : NULL);
    return portArmMeshBuildJoinedSurface(native,cuff,bond,parts,paNativePoint,(void *)pose,light,255,
        pose->stitch ? paWristJoin : NULL,preserve ? paNativeSurface : NULL);
}
