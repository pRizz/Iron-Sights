/* test_tvos_http.sh's cases for port/src/port_tvos_http.m (TV-003 Task 9):
 * each fetches one path from scripts/port/tvos_http_fixture.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "port_tvos_http.h"

static int failures;

#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "%s:%d: %s: FAIL: %s\n", __FILE__, __LINE__, __func__, #cond); failures++; } } while (0)

typedef struct Got {
    unsigned char data[4096];
    size_t size;
    size_t cap;            /* the sink refuses past this many bytes */
    int cancel_after;      /* cancelled() answers yes once this many bytes came */
} Got;

static int sinkInto(void *ctx, const unsigned char *data, size_t size)
{
    Got *got = ctx;
    if (got->size + size > got->cap) return 0;
    if (got->size + size <= sizeof(got->data)) memcpy(got->data + got->size, data, size);
    got->size += size;
    return 1;
}

static int cancelledAfter(void *ctx)
{
    const Got *got = ctx;
    return got->cancel_after > 0 && got->size >= (size_t) got->cancel_after;
}

static const char *base;

static int get(const char *path, Got *got, char *reason, int *retry_after)
{
    char url[256];
    snprintf(url, sizeof url, "%s%s", base, path);
    reason[0] = '\0';
    return portTvosHttpGet(url, sinkInto, cancelledAfter, got, reason, 64, retry_after);
}

static void ok_hands_over_the_whole_body(void)
{
    // Arrange
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;

    // Act
    const int ok = get("/ok", &got, reason, &retry);

    // Assert
    CHECK(ok == 1);
    CHECK(got.size == 3000);
    CHECK(got.data[0] == 0 && got.data[250] == 250 && got.data[251] == 0 && got.data[2999] == 2999 % 251);
    CHECK(retry == -1);
}

static void redirect_is_followed(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(get("/redirect", &got, reason, &retry) == 1);
    CHECK(got.size == 3000);
}

static void busy_answer_keeps_its_retry_after(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(get("/busy", &got, reason, &retry) == 0);
    CHECK(strcmp(reason, "Server error 503") == 0);
    CHECK(retry == 7);
    CHECK(got.size == 0);   /* an error page is not the file */
}

static void busy_answer_without_retry_after_waits_zero(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(get("/limited", &got, reason, &retry) == 0);
    CHECK(strcmp(reason, "Server error 429") == 0);
    CHECK(retry == 0);
}

static void missing_file_is_a_server_error_without_a_wait(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(get("/missing", &got, reason, &retry) == 0);
    CHECK(strcmp(reason, "Server error 404") == 0);
    CHECK(retry == -1);
}

static void sink_refusal_is_file_too_large(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(get("/big", &got, reason, &retry) == 0);
    CHECK(strcmp(reason, "File too large") == 0);
}

static void cancel_stops_a_slow_download(void)
{
    // Arrange: the fixture sends 1 KB every 100 ms for a minute
    Got got = { .cap = 1u << 20, .cancel_after = 2048 };
    char reason[64];
    int retry = -1;
    const time_t start = time(NULL);

    // Act
    const int ok = get("/slow", &got, reason, &retry);

    // Assert
    CHECK(ok == 0);
    CHECK(strcmp(reason, "Cancelled") == 0);
    CHECK(time(NULL) - start < 10);
}

static void closed_port_is_no_connection(void)
{
    Got got = { .cap = 1u << 20 };
    char reason[64];
    int retry = -1;
    CHECK(portTvosHttpGet("http://127.0.0.1:9/ok", sinkInto, cancelledAfter, &got, reason, sizeof reason, &retry) == 0);
    CHECK(strcmp(reason, "No connection") == 0);
}

int main(int argc, char **argv)
{
    char url[64];
    if (argc != 2) {
        fprintf(stderr, "usage: %s PORT\n", argv[0]);
        return 2;
    }
    snprintf(url, sizeof url, "http://127.0.0.1:%s", argv[1]);
    base = url;
    ok_hands_over_the_whole_body();
    redirect_is_followed();
    busy_answer_keeps_its_retry_after();
    busy_answer_without_retry_after_waits_zero();
    missing_file_is_a_server_error_without_a_wait();
    sink_refusal_is_file_too_large();
    cancel_stops_a_slow_download();
    closed_port_is_no_connection();
    if (failures != 0) {
        fprintf(stderr, "test_tvos_http: %d failed\n", failures);
        return 1;
    }
    puts("test_tvos_http: PASS");
    return 0;
}
