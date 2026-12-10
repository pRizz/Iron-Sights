/* HTTPS downloads on tvOS (TV-003 Task 9, decision 4): tvOS has neither
 * WinHTTP nor a libcurl to load, so the Enhanced pack and HD texture
 * downloads (port/fast3d/enhanced_fonts_http.cpp) go through NSURLSession. */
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

#ifdef __cplusplus
}
#endif

#endif
