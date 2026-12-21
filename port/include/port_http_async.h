#ifndef PORT_HTTP_ASYNC_H
#define PORT_HTTP_ASYNC_H

/* HTTP requests that never hold the game (FORK-136): a request is sent on a
 * thread of its own, and its answer is handed to the caller's function by
 * portHttpAsyncPump, which the game loop calls directly once a frame. So every
 * answer arrives on the game thread, and never from inside the call that
 * started it. The transports are the downloads' own
 * (port/fast3d/enhanced_fonts_http.cpp: WinHTTP, or libcurl loaded when first
 * needed). Plain C types only: the game's headers are not needed here. */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortHttpAnswer {
    int answered;       /* 1: a server answered, and status and body hold; 0: none did */
    int status;         /* the HTTP status */
    const char *body;   /* the answer's bytes, with a NUL after them; never NULL */
    size_t body_size;   /* without that NUL */
    const char *reason; /* why no server answered ("No connection"); "" otherwise */
} PortHttpAnswer;

/* Told a request's answer, on the game thread. answer and what it points at
 * last only for the call. */
typedef void (*PortHttpDone)(const PortHttpAnswer *answer, void *user);

/* 1 when this build and machine can send a request (Linux needs libcurl). */
int portHttpAsyncAvailable(void);

/* Sends a GET, or a POST of maybe_post when it is not NULL (as
 * maybe_content_type, or form data when that is NULL or empty), with
 * user_agent. done is always called, exactly once, from a later
 * portHttpAsyncPump. The strings are copied. */
void portHttpAsyncStart(const char *url, const char *maybe_post, const char *maybe_content_type, const char *user_agent,
                        PortHttpDone done, void *user);

/* Hands every finished request's answer to its function. Costs one atomic
 * read when nothing has finished. Game thread only. */
void portHttpAsyncPump(void);

/* How many requests have been started and not yet handed back. */
int portHttpAsyncPending(void);

#ifdef __cplusplus
}
#endif

#endif
