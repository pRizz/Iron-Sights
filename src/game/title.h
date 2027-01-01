#ifndef _INTRO_LOGOS_H_
#define _INTRO_LOGOS_H_
#include <ultra64.h>

extern void *barrelDisplayListPtr;
extern Gfx *gunbarrelgfxListPointer;
extern Mtx *matrixBufferRareLogo0;
extern Mtx *matrixBufferGunbarrel0;
extern Mtx *matrixBufferRareLogo1;
extern Mtx *matrixBufferRareLogo2;
extern Mtx *matrixBufferGunbarrel1;
extern Mtx *matrixBufferIntroBackdrop;
extern Mtx *matrixBufferIntroBond;
extern f32 x;
extern f32 y;
extern f32 titleTransitionX;
extern f32 titleTransitionY;
extern s16 word_CODE_bss_80069584;
extern u8 *dword_CODE_bss_80069588;
extern u8 *dword_CODE_bss_8006958C;
extern u8 *virtualaddress;
extern s32 gunbarrelTimer;

extern u32 D_8002A7D0;
struct FolderSelectColour;
Gfx *titleRenderFolderMenuBackground(Gfx *gdl, s32 xOffset, struct FolderSelectColour *topColour, struct FolderSelectColour *bottomColour);
Gfx *retrieve_display_rareware_logo(Gfx *gdl);
Gfx *renderGunbarrelEyeIntroSequence(Gfx *gdl);
void setupRarewareLogoData(u8 *address, s32 size);
void sub_GAME_7F008DE4(u8 **addr, s32 *size);
void initializeGunBarrelIntro(u8 *gfxBuffer, s32 bufferSize);
/* PORT: prototypes for title.c functions that other files called undeclared (implicit int: a pointer/float/narrow return was garbled on 64-bit) */
Gfx *retrieve_display_rareware_logo(Gfx *gdl);
Gfx *renderGunbarrelEyeIntroSequence(Gfx *gdl);

#endif
