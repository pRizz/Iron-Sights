/* HTTPS downloads on tvOS (TV-003 Task 9, decision 4): tvOS has neither
 * WinHTTP nor a libcurl to load, so the Enhanced pack and HD texture
 * downloads (port/fast3d/enhanced_fonts_http.cpp) go through NSURLSession,
 * and so do the RetroAchievements client's requests (RA-TV, FORK-136). */
#ifndef PORT_TVOS_HTTP_H
#define PORT_TVOS_HTTP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Fetches URL, following redirects, and hands each piece of a 200 answer's
 * body to SINK as it arrives; SINK returns 0 to stop ("File too large").
 * CANCELLED is asked about ten times a second and stops it when it returns
 * nonzero. Both get CTX. Gives up after 30 s with no data. Returns 1 when
 * the whole body of a 200 answer was handed over; otherwise 0, with a short
 * reason in REASON ("No connection", "Timed out", "Secure link failed",
 * "Server error N", "File too large", "Cancelled", "Download failed"). On
 * 429, 502, 503 or 504 it sets *RETRY_AFTER to the answer's Retry-After in
 * seconds (at most 3600; 0 when it names none) and leaves it alone
 * otherwise. Blocks its caller: call it from a worker thread. */
int portTvosHttpGet(const char *url, int (*sink)(void *ctx, const unsigned char *data, size_t size),
                    int (*cancelled)(void *ctx), void *ctx, char *reason, size_t reason_size, int *retry_after);

/* One request whose answer the caller reads itself: a GET, or a POST of BODY
 * (BODY_SIZE bytes) when POST is nonzero, sent with USER_AGENT ("IronSights"
 * when NULL or empty) and, for a POST, CONTENT_TYPE (NULL or empty:
 * application/x-www-form-urlencoded). Follows redirects. Hands the body of an
 * answer of any status to SINK, which returns 0 to stop ("Answer too large"),
 * and sets *STATUS to the answer's status, 0 when none came. CANCELLED and CTX
 * are as portTvosHttpGet's. Gives up 30 s after it starts, or after 30 s with
 * no data. Returns 1 once a server answered, whatever its status; otherwise
 * 0, with a reason in REASON as portTvosHttpGet's. Blocks its caller: call it
 * from a worker thread. */
int portTvosHttpRequest(const char *url, const char *user_agent, int post, const char *body, size_t body_size,
                        const char *content_type,
                        int (*sink)(void *ctx, const unsigned char *data, size_t size),
                        int (*cancelled)(void *ctx), void *ctx, long *status, char *reason, size_t reason_size);

#ifdef __cplusplus
}
#endif

#endif
