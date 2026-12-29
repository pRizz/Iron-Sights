#ifndef MIDAS_WEB_AUDIO_OUTPUT_H
#define MIDAS_WEB_AUDIO_OUTPUT_H

/* The browser's sound output (FORK-041): a queue of the synthesizer's frames
 * (22050 Hz, 16 bits, stereo), counted in their bytes. It is the render-thread
 * queue in audio_output.js, or without AudioWorklet an SDL stream that SDL
 * plays from the game's thread. audio_bridge.inl's pump is its one caller. */
int portWebAudioOpen(void); /* 1 when an output is open */
void portWebAudioClose(void);
void portWebAudioPause(int paused);
void portWebAudioQueue(const void *data, unsigned bytes);
unsigned portWebAudioQueued(void);
void portWebAudioClear(void);
int portWebAudioUnderruns(void);
int portWebAudioOnRenderThread(void);

#endif
