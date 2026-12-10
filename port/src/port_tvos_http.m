/* HTTPS downloads on tvOS through NSURLSession (TV-003 Task 9): see
 * port/include/port_tvos_http.h. */
#import <Foundation/Foundation.h>

#include <stdio.h>
#include <stdlib.h>

#include "port_tvos_http.h"

/* One download: the session's delegate, called on its own serial queue. */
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
    if (status == 200) {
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

int portTvosHttpGet(const char *url, int (*sink)(void *ctx, const unsigned char *data, size_t size),
                    int (*cancelled)(void *ctx), void *ctx, char *reason, size_t reason_size, int *retry_after)
{
    @autoreleasepool {
        NSURL *address = url != NULL ? [NSURL URLWithString:[NSString stringWithUTF8String:url]] : nil;
        if (address == nil || sink == NULL) {
            setReason(reason, reason_size, "Download failed");
            return 0;
        }
        PortTvosHttpGet *get = [PortTvosHttpGet new];
        get->sink = sink;
        get->ctx = ctx;
        get->done = dispatch_semaphore_create(0);
        get->retryAfter = -1;

        NSURLSessionConfiguration *config = [NSURLSessionConfiguration ephemeralSessionConfiguration];
        config.timeoutIntervalForRequest = 30;   /* 30 s with no data gives up, as libcurl's stall limit */
        config.HTTPAdditionalHeaders = @{ @"User-Agent" : @"IronSights" };
        NSOperationQueue *queue = [NSOperationQueue new];
        queue.maxConcurrentOperationCount = 1;
        NSURLSession *session = [NSURLSession sessionWithConfiguration:config delegate:get delegateQueue:queue];
        NSURLSessionDataTask *task = [session dataTaskWithURL:address];
        BOOL userCancelled = NO;

        [task resume];
        while (dispatch_semaphore_wait(get->done, dispatch_time(DISPATCH_TIME_NOW, 100 * NSEC_PER_MSEC)) != 0) {
            if (!userCancelled && cancelled != NULL && cancelled(ctx)) {
                userCancelled = YES;
                [task cancel];
            }
        }
        [session invalidateAndCancel];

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
