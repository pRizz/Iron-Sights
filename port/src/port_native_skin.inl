/* port_native_skin.inl - FORK-017: the native forearm's skin mapping. Part
 * of port_native_arms.c, included where these functions stood; apart only
 * for that file's length, as port_native_arm_memo.inl is. */
/* Sample the native forearm's material mapping, never its deformed geometry.
 * The watch wrist keeps its fitted shape, while UVs and vertex shade agree
 * with the unchanged hand on the other side of their shared interface. */
static void paSkinSetup(NativeArmPose *pose,const ModelRoData_DisplayListRecord *data,const NativeArmLayout *layout)
{
    const Vtx *cache[16]={0}; uintptr_t image=0; s32 i,j;
    pose->skinCount=0;
    for(i=0;i<4096;i++) {
        const Gfx *cmd=data->Primary+i; u32 op=GFX_OP(cmd),w0=GFX_W0(cmd); uintptr_t w1=GFX_W1_ADDR(cmd);
        if(op==(u8)G_ENDDL) return;
        if(op==G_SETTIMG) image=w1;
        else if(op==G_VTX) {
            s32 n=(w0&65535)/sizeof(Vtx),first=(w0>>16)&15;
            const Vtx *v=(const Vtx *)((uintptr_t)data->BaseAddr+(w1&0xffffff));
            for(j=0;j<n;j++) cache[first+j]=v+j;
        } else if(op==(u8)G_TRI1 || op==(u8)G_TRI4) for(j=0;j<(op==(u8)G_TRI4?4:1);j++) {
            s32 a,b,c;
            if(op==(u8)G_TRI1) {a=((w1>>16)&255)/10;b=((w1>>8)&255)/10;c=(w1&255)/10;}
            else {a=(w1>>(j*8))&15;b=(w1>>(j*8+4))&15;c=(w0>>(j*4))&15;}
            if(a==b || b==c || a==c || paKeepHand(cache[a],cache[b],cache[c],0,(void *)layout)) continue;
            if(pose->skinCount==PA_SKIN_TRIANGLES) {pose->skinCount=0;return;}
            NativeSkinTriangle *triangle=pose->skin+pose->skinCount++;
            triangle->image=image; triangle->v[0]=*cache[a];triangle->v[1]=*cache[b];triangle->v[2]=*cache[c];
        }
    }
    pose->skinCount=0;
}

static f32 paDot(const coord3d *a,const coord3d *b) {return a->x*b->x+a->y*b->y+a->z*b->z;}
static coord3d paSubtract(coord3d a,coord3d b) {return (coord3d){a.x-b.x,a.y-b.y,a.z-b.z};}
static f32 paSkinWeights(const NativeSkinTriangle *triangle,coord3d point,f32 *weights)
{
    coord3d v[3],ab,ac,ap; f32 best=1e30f; s32 i,k;
    for(i=0;i<3;i++) for(k=0;k<3;k++) v[i].f[k]=triangle->v[i].v.ob[k];
    ab=paSubtract(v[1],v[0]);ac=paSubtract(v[2],v[0]);ap=paSubtract(point,v[0]);
    { f32 aa=paDot(&ab,&ab),cc=paDot(&ac,&ac),cross=paDot(&ab,&ac),d=aa*cc-cross*cross;
      if(d>.0001f) {
        f32 u=(cc*paDot(&ab,&ap)-cross*paDot(&ac,&ap))/d;
        f32 w=(aa*paDot(&ac,&ap)-cross*paDot(&ab,&ap))/d;
        if(u>=0 && w>=0 && u+w<=1) {
            coord3d delta={ap.x-u*ab.x-w*ac.x,ap.y-u*ab.y-w*ac.y,ap.z-u*ab.z-w*ac.z};
            best=paDot(&delta,&delta);weights[0]=1-u-w;weights[1]=u;weights[2]=w;
        }
      }
    }
    for(i=0;i<3;i++) {
        s32 next=(i+1)%3; coord3d edge=paSubtract(v[next],v[i]),offset=paSubtract(point,v[i]),delta;
        f32 length=paDot(&edge,&edge),t=length>0 ? paDot(&edge,&offset)/length : 0,distance;
        if(t<0)t=0;if(t>1)t=1;
        delta=(coord3d){offset.x-t*edge.x,offset.y-t*edge.y,offset.z-t*edge.z};distance=paDot(&delta,&delta);
        if(distance<best) {best=distance;weights[0]=weights[1]=weights[2]=0;weights[i]=1-t;weights[next]=t;}
    }
    return best;
}

/* The nearest skin triangle (or -1) and its weights, kept by grips (FORK-075). */
static s32 paSurfaceSelect(const coord3d *source,uintptr_t image,const NativeArmPose *pose,f32 *weights)
{
    NativeArmPose sample; coord3d point; f32 best=1e30f; s32 i,selected=-1;
    if(!pose->skinCount) return -1;
    sample=*pose;sample.extension=1;paNativePoint(source,&point,PORT_ARM_FOREARM,&sample);
    for(i=0;i<pose->skinCount;i++) if(pose->skin[i].image==image) {
        f32 candidate[3],distance=paSkinWeights(pose->skin+i,point,candidate);
        if(distance<best) {best=distance;selected=i;memcpy(weights,candidate,3*sizeof(f32));}
    }
    return selected;
}
static void paSurfaceApply(const NativeArmPose *pose,s32 index,const f32 *weights,Vtx *vertex,f32 light)
{
    const NativeSkinTriangle *selected; s32 i,j;
    if(index<0) return;
    selected=pose->skin+index;
    for(i=0;i<2;i++) {
        f32 value=0;for(j=0;j<3;j++) value+=weights[j]*selected->v[j].v.tc[i];
        vertex->v.tc[i]=(s16)value;
    }
    for(i=0;i<3;i++) {
        f32 value=0;for(j=0;j<3;j++) value+=weights[j]*selected->v[j].v.cn[i];
        value*=light;if(value<0)value=0;if(value>255)value=255;vertex->v.cn[i]=(u8)value;
    }
}
static void paNativeSurface(const coord3d *source,uintptr_t image,Vtx *vertex,f32 light,void *context)
{ f32 w[3]; paSurfaceApply(context,paSurfaceSelect(source,image,context,w),w,vertex,light); }
