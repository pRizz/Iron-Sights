/* HTTPS downloads on tvOS through NSURLSession (TV-003 Task 9), and one
 * request whose answer the caller reads (RA-TV, FORK-136): see
 * port/include/port_tvos_http.h. */
#import <Foundation/Foundation.h>

#include <stdio.h>
#include <stdlib.h>

#include "port_tvos_http.h"

/* One download or request: the session's delegate, called on its own serial
 * queue. */
@interface PortTvosHttpGet : NSObject <NSURLSessionDataDelegate>
@end

@implementation PortTvosHttpGet {
@public
    int (*sink)(void *ctx, const unsigned char *data, size_t size);
    void *ctx;
    dispatch_semaphore_t done;
    long status;          /* 0 until an answer came */
    long retryAfter;      /* the answer's Retry-After in seconds, -1 none */
    BOOL refused;         /* the sink said stop */
    BOOL keepErrorBody;   /* a request: the body of an answer of any status goes to the sink */
    NSError *error;
}

- (void)URLSession:(NSURLSession *)session
              dataTask:(NSURLSessionDataTask *)task
    didReceiveResponse:(NSURLResponse *)response
     completionHandler:(void (^)(NSURLSessionResponseDisposition))completionHandler
{
    (void) session;
    (void) task;
    NSHTTPURLResponse *http = [response isKindOfClass:[NSHTTPURLResponse class]] ? (NSHTTPURLResponse *) response : nil;
    status = http != nil ? (long) http.statusCode : -1;
    if (status == 200 || (keepErrorBody && status > 0)) {
        completionHandler(NSURLSessionResponseAllow);
        return;
    }
    /* an error page is not the file: keep only the server's wait */
    NSString *wait = http != nil ? [http valueForHTTPHeaderField:@"Retry-After"] : nil;
    if (wait != nil) {
        char *end = NULL;
        const long seconds = strtol(wait.UTF8String, &end, 10);
        retryAfter = (end != wait.UTF8String && *end == '\0' && seconds > 0) ? seconds : 0;
    }
    completionHandler(NSURLSessionResponseCancel);
}

- (void)URLSession:(NSURLSession *)session dataTask:(NSURLSessionDataTask *)task didReceiveData:(NSData *)data
{
    (void) session;
    if (refused) return;
    [data enumerateByteRangesUsingBlock:^(const void *bytes, NSRange range, BOOL *stop) {
        if (!self->sink(self->ctx, (const unsigned char *) bytes, range.length)) {
            self->refused = YES;
            *stop = YES;
        }
    }];
    if (refused) [task cancel];
}

- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task didCompleteWithError:(NSError *)err
{
    (void) session;
    (void) task;
    error = err;
    dispatch_semaphore_signal(done);
}

@end

static void setReason(char *reason, size_t reason_size, const char *text)
{
    if (reason != NULL && reason_size > 0) snprintf(reason, reason_size, "%s", text);
}

static const char *errorReason(NSError *error)
{
    if (![error.domain isEqualToString:NSURLErrorDomain]) return "Download failed";
    switch (error.code) {
    case NSURLErrorCannotFindHost:
    case NSURLErrorCannotConnectToHost:
    case NSURLErrorNotConnectedToInternet:
    case NSURLErrorNetworkConnectionLost:
    case NSURLErrorDNSLookupFailed:
        return "No connection";
    case NSURLErrorTimedOut:
        return "Timed out";
    case NSURLErrorSecureConnectionFailed:
    case NSURLErrorServerCertificateHasBadDate:
    case NSURLErrorServerCertificateUntrusted:
    case NSURLErrorServerCertificateHasUnknownRoot:
    case NSURLErrorServerCertificateNotYetValid:
    case NSURLErrorClientCertificateRejected:
    case NSURLErrorClientCertificateRequired:
        return "Secure link failed";
    default:
        return "Download failed";
    }
}

/* Runs REQUEST on a session of its own, with AGENT as its User-Agent, and
 * waits for it to end, asking CANCELLED ten times a second. LIMIT, when above
 * zero, is the seconds the whole request may take. Returns whether CANCELLED
 * stopped it. */
static BOOL runTask(PortTvosHttpGet *get, NSURLRequest *request, NSString *agent, NSTimeInterval limit,
                    int (*cancelled)(void *ctx), void *ctx)
{
    NSURLSessionConfiguration *config = [NSURLSessionConfiguration ephemeralSessionConfiguration];
    config.timeoutIntervalForRequest = 30;   /* 30 s with no data gives up, as libcurl's stall limit */
    if (limit > 0) config.timeoutIntervalForResource = limit;
    config.HTTPAdditionalHeaders = @{ @"User-Agent" : agent };
    NSOperationQueue *queue = [NSOperationQueue new];
    queue.maxConcurrentOperationCount = 1;
    NSURLSession *session = [NSURLSession sessionWithConfiguration:config delegate:get delegateQueue:queue];
    NSURLSessionDataTask *task = [session dataTaskWithRequest:request];
    BOOL userCancelled = NO;

    [task resume];
    while (dispatch_semaphore_wait(get->done, dispatch_time(DISPATCH_TIME_NOW, 100 * NSEC_PER_MSEC)) != 0) {
        if (!userCancelled && cancelled != NULL && cancelled(ctx)) {
            userCancelled = YES;
            [task cancel];
        }
    }
    [session invalidateAndCancel];
    return userCancelled;
}

static PortTvosHttpGet *newCall(int (*sink)(void *ctx, const unsigned char *data, size_t size), void *ctx)
{
    PortTvosHttpGet *get = [PortTvosHttpGet new];
    get->sink = sink;
    get->ctx = ctx;
    get->done = dispatch_semaphore_create(0);
    get->retryAfter = -1;
    return get;
}

int portTvosHttpGet(const char *url, int (*sink)(void *ctx, const unsigned char *data, size_t size),
                    int (*cancelled)(void *ctx), void *ctx, char *reason, size_t reason_size, int *retry_after)
{
    @autoreleasepool {
        NSURL *address = url != NULL ? [NSURL URLWithString:[NSString stringWithUTF8String:url]] : nil;
        if (address == nil || sink == NULL) {
            setReason(reason, reason_size, "Download failed");
            return 0;
        }
        PortTvosHttpGet *get = newCall(sink, ctx);
        const BOOL userCancelled = runTask(get, [NSURLRequest requestWithURL:address], @"IronSights", 0, cancelled, ctx);

        if (get->refused) {
            setReason(reason, reason_size, "File too large");
            return 0;
        }
        if (userCancelled) {
            setReason(reason, reason_size, "Cancelled");
            return 0;
        }
        if (get->status != 0 && get->status != 200) {
            char text[32];
            const long s = get->status;
            snprintf(text, sizeof text, "Server error %ld", s);
            setReason(reason, reason_size, text);
            if ((s == 429 || s == 502 || s == 503 || s == 504) && retry_after != NULL) {
                *retry_after = get->retryAfter > 0 ? (int) (get->retryAfter < 3600 ? get->retryAfter : 3600) : 0;
            }
            return 0;
        }
        if (get->error != nil) {
            setReason(reason, reason_size, errorReason(get->error));
            return 0;
        }
        return get->status == 200;
    }
}

int portTvosHttpRequest(const char *url, const char *user_agent, int post, const char *body, size_t body_size,
                        const char *content_type,
                        int (*sink)(void *ctx, const unsigned char *data, size_t size),
                        int (*cancelled)(void *ctx), void *ctx, long *status, char *reason, size_t reason_size)
{
    @autoreleasepool {
        NSURL *address = url != NULL ? [NSURL URLWithString:[NSString stringWithUTF8String:url]] : nil;
        if (status != NULL) *status = 0;
        if (address == nil || sink == NULL) {
            setReason(reason, reason_size, "Download failed");
            return 0;
        }
        NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:address];
        if (post) {
            const BOOL typed = content_type != NULL && content_type[0] != '\0';
            request.HTTPMethod = @"POST";
            request.HTTPBody = body != NULL ? [NSData dataWithBytes:body length:body_size] : [NSData data];
            [request setValue:typed ? [NSString stringWithUTF8String:content_type] : @"application/x-www-form-urlencoded"
                forHTTPHeaderField:@"Content-Type"];
        }
        NSString *agent = (user_agent != NULL && user_agent[0] != '\0') ? [NSString stringWithUTF8String:user_agent] : nil;
        PortTvosHttpGet *get = newCall(sink, ctx);
        get->keepErrorBody = YES;
        /* 30 s for the whole request, as libcurl's limit for one (kOptTimeout) */
        const BOOL userCancelled = runTask(get, request, agent != nil ? agent : @"IronSights", 30, cancelled, ctx);

        if (status != NULL && get->status > 0) *status = get->status;
        if (get->refused) {
            setReason(reason, reason_size, "Answer too large");
            return 0;
        }
        if (userCancelled) {
            setReason(reason, reason_size, "Cancelled");
            return 0;
        }
        if (get->error != nil) {
            setReason(reason, reason_size, errorReason(get->error));
            return 0;
        }
        if (get->status <= 0) {
            setReason(reason, reason_size, "Download failed");
            return 0;
        }
        return 1;
    }
}
