#ifndef MIDAS_WEB_AUDIO_CONFIG_H
#define MIDAS_WEB_AUDIO_CONFIG_H

/* The browser's sound pump (audio_bridge.inl, FORK-041). Its names say WEB
 * since upstream 1.1.0's audio_pc.c has figures of its own for its thread. */

/* The queue plays on the audio thread, so its depth is how long the game thread
 * can stall (at 88200 bytes/s). Gameplay keeps sound effects prompt; menus and
 * cutscenes, where level loads happen, hold more. Levels stay at the target
 * rather than half of it, so the margin is the same after every top-up. */
#define PORT_WEB_AUDIO_TARGET      7056      /* 80 ms in gameplay */
#define PORT_WEB_AUDIO_TARGET_IDLE 17640     /* 200 ms outside gameplay */
#define PORT_WEB_AUDIO_TARGET_MAX  (12 * 1024)
#define PORT_WEB_AUDIO_QUEUE_MAX   (48 * 1024)

/* Without AudioWorklet SDL's own output runs on the game's thread at the
 * AudioContext's rate (often 48 kHz), not the synthesizer's 22050 Hz. A 256
 * sample period gives only 5.3 ms to service it, so it asks for 512. */
#define PORT_WEB_AUDIO_DEV_SAMPLES "512"

#endif
