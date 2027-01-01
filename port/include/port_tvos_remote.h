#ifndef PORT_TVOS_REMOTE_H
#define PORT_TVOS_REMOTE_H

/* The Siri Remote's keys as a virtual remote (TV-003, port_tvos_remote.c). */
#include <SDL3/SDL.h>

/* 1 when KEY (a key down or up) is one of the remote's, taken for the
 * virtual remote: the caller lets it go no further. */
int portTvosRemoteKey(const SDL_KeyboardEvent *key);

/* Once a poll, before the pads are read: attaches the virtual remote at the
 * first key and sets its controls. */
void portTvosRemoteTick(void);

/* Once a game tick (portInputMouseTickConsume): the remote keys' minimum
 * holds advance by a tick and the time since the last. */
void portTvosRemoteTickConsume(void);

#endif
