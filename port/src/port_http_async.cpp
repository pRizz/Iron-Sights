/* HTTP requests that never hold the game (port_http_async.h, FORK-136). Each
 * request runs the downloads' request transport on a detached thread and
 * queues its answer; portHttpAsyncPump, on the game thread, hands the queued
 * answers to their functions. Built without the game's include folders, as
 * the transport it wraps is (CMakeLists.txt). */
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../include/port_http_async.h"
#include "../fast3d/enhanced_fonts_download.h"

namespace {

struct Finished {
    PortHttpDone done = nullptr;
    void *user = nullptr;
    bool answered = false;
    long status = 0;
    std::vector<uint8_t> body;
    std::string reason;
};

/* Shared with the request threads, which may outlive the game's own
 * shutdown: allocated once and never freed. */
struct Queue {
    std::mutex mutex;
    std::deque<Finished> finished;
    std::atomic<int> ready{0};    /* answers waiting for the pump */
    std::atomic<int> pending{0};  /* started and not yet handed back */
    std::atomic<bool> cancel{false};
};

Queue &queue() {
    static Queue *const shared = new Queue();
    return *shared;
}

void push(Finished &&finished) {
    Queue &q = queue();
    std::lock_guard<std::mutex> lock(q.mutex);
    q.finished.push_back(std::move(finished));
    q.ready.fetch_add(1);
}

void work(enhanced_fonts_download::RequestTransport transport, enhanced_fonts_download::Request request,
          PortHttpDone done, void *user) {
    Finished finished;
    finished.done = done;
    finished.user = user;
    enhanced_fonts_download::Response response;
    enhanced_fonts_download::Failure failure;
    finished.answered = transport(request, response, failure, queue().cancel);
    finished.status = response.status;
    finished.body = std::move(response.body);
    finished.reason = finished.answered ? std::string() : (failure.reason.empty() ? "Request failed" : failure.reason);
    push(std::move(finished));
}

}  // namespace

extern "C" int portHttpAsyncAvailable(void) {
    return enhanced_fonts_download::platform_request_transport() ? 1 : 0;
}

extern "C" void portHttpAsyncStart(const char *url, const char *maybe_post, const char *maybe_content_type,
                                   const char *user_agent, PortHttpDone done, void *user) {
    enhanced_fonts_download::Request request;
    request.url = url != nullptr ? url : "";
    request.user_agent = user_agent != nullptr ? user_agent : "";
    request.post = maybe_post != nullptr;
    if (maybe_post != nullptr) request.body = maybe_post;
    if (maybe_content_type != nullptr) request.content_type = maybe_content_type;

    queue().pending.fetch_add(1);
    auto transport = enhanced_fonts_download::platform_request_transport();
    if (!transport) {
        /* still answered from the pump, so a caller sees one order of events */
        Finished finished;
        finished.done = done;
        finished.user = user;
        finished.reason = "No HTTPS transport";
        push(std::move(finished));
        return;
    }
    std::thread(work, std::move(transport), std::move(request), done, user).detach();
}

extern "C" void portHttpAsyncPump(void) {
    Queue &q = queue();
    if (q.ready.load() == 0) return;
    std::deque<Finished> batch;
    {
        std::lock_guard<std::mutex> lock(q.mutex);
        batch.swap(q.finished);
        q.ready.store(0);
    }
    /* outside the lock: a function may start another request */
    for (Finished &finished : batch) {
        finished.body.push_back(0);
        PortHttpAnswer answer;
        answer.answered = finished.answered ? 1 : 0;
        answer.status = int(finished.status);
        answer.body = reinterpret_cast<const char *>(finished.body.data());
        answer.body_size = finished.body.size() - 1;
        answer.reason = finished.reason.c_str();
        q.pending.fetch_sub(1);
        if (finished.done != nullptr) finished.done(&answer, finished.user);
    }
}

extern "C" int portHttpAsyncPending(void) {
    return queue().pending.load();
}
