/* HDR Output on an Apple TV (TV-006, FORK-082): the surfaces the renderer's
 * last pass draws the frame into, the layer that shows them, and the
 * television's mode. port/src/port_tvos_hdr.m; built only into the tvOS
 * video trees.
 *
 * SDL's own framebuffer on tvOS is 8-bit (EAGL has no other), so it cannot
 * carry what is above white. With HDR Output on, the frame goes instead
 * into one of two half-float IOSurfaces, which OpenGL ES takes as a
 * texture's storage, and a layer over SDL's view shows the one just drawn,
 * marked for the screen's high dynamic range (CALayer.preferredDynamicRange,
 * tvOS 26). No Metal is used. Measured on an Apple TV 4K (tvOS 27.2.1) with
 * a probe, 2026-12-12: values to 6 times white showed as steps brighter
 * than white; under a load that left the GPU a frame behind, no frame was
 * shown before it was finished (15 screenshots); and SDL's swap, kept for
 * the purpose, still paces the frames.
 *
 * Two things the system does not do by itself:
 *   - The television is in an SDR mode unless the Apple TV's Format is an
 *     HDR one. portTvosHdrPoll asks for an HDR10 mode, as a video player
 *     does for HDR video (AVDisplayManager); tvOS grants it when Match
 *     Dynamic Range is on, and the screen is black for about 2 s while the
 *     television changes. With Match Content off and an SDR Format the
 *     picture is not HDR and what is above white clips; tvOS gives the game
 *     no way to tell, so the row's help says what to set.
 *   - tvOS does not say how far above white the television can go: the
 *     screen's headroom read 1.0 to 1.2 in every mode. The headroom is
 *     taken as PORT_TVOS_HDR_HEADROOM (the owner's decision, 2026-12-12),
 *     which HDR Brightness shares as on a Mac (port_macos.h). */
#ifndef PORT_TVOS_HDR_H
#define PORT_TVOS_HDR_H

#ifdef __cplusplus
extern "C" {
#endif

#define PORT_TVOS_HDR_HEADROOM 4.0
#define PORT_TVOS_HDR_SURFACES 2

/* Any thread. System: 1 on tvOS 26 or later, where a layer can ask for the
 * high range; 0 in the simulator, whose OpenGL ES cannot take a surface as
 * a texture. Display: 1 while tvOS says this Apple TV and its television
 * can show HDR video. */
int portTvosHdrSystemOk(void);
int portTvosHdrDisplayOk(void);

/* The render thread, with the game's OpenGL ES context current.
 * MakeSurfaces makes the surfaces at that size, dropping any earlier ones;
 * 1 when both were made. BindSurface makes surface INDEX the storage of the
 * texture bound to GL_TEXTURE_2D; 1 when OpenGL ES took it. Show has the
 * layer show surface INDEX, whose frame the caller has flushed; nothing
 * when the layer is not up yet. DropSurfaces frees them; the layer keeps
 * the one it shows until it goes. */
int portTvosHdrMakeSurfaces(int width, int height);
int portTvosHdrBindSurface(int index);
void portTvosHdrShow(int index);
void portTvosHdrDropSurfaces(void);

/* The main thread (from another, the work is passed to it): with WANTED 1,
 * put the layer over the view of UIWINDOW, SDL's UIWindow, and ask the
 * television for an HDR mode; with 0, take the layer away and give the
 * television back its own mode. Logs "ge: tvos: HDR Output ...". */
void portTvosHdrPoll(void *uiWindow, int wanted);

#ifdef __cplusplus
}
#endif

#endif
