/* The HTTPS transports (port/fast3d/enhanced_fonts_http.cpp) against the
 * local fixture (http_fixture.py), run by test_http_transport.sh with the
 * fixture's base URL: test_http_transport http://127.0.0.1:PORT
 * Prints "ok: NAME" for each check that holds and "FAIL: NAME: why" for each
 * that does not; exits 1 on any failure. Asks no host but 127.0.0.1. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <string>
#include <thread>
#include <vector>

#if !defined(__APPLE__)
#include <dlfcn.h>
#endif

#include "enhanced_fonts_download.h"

namespace efd = enhanced_fonts_download;

namespace {

const std::string kOkBody = "Iron Sights fixture body\n";
constexpr size_t kBigSize = size_t(2) << 20;
constexpr auto kCancelLimit = std::chrono::seconds(2);
int failures = 0;

void check(bool held, const std::string &name, const std::string &why) {
    if (held) {
        std::printf("ok: %s\n", name.c_str());
        return;
    }
    std::printf("FAIL: %s: %s\n", name.c_str(), why.c_str());
    failures++;
}

struct Result {
    bool ok = false;
    efd::Failure failure;
    std::string body;
};

Result fetch(const efd::Transport &transport, const std::string &url) {
    Result result;
    std::vector<uint8_t> out;
    std::atomic<bool> cancel{false};
    result.ok = transport(url, out, result.failure, cancel);
    result.body.assign(out.begin(), out.end());
    return result;
}

Result stream(const efd::StreamTransport &transport, const std::string &url) {
    Result result;
    std::atomic<bool> cancel{false};
    result.ok = transport(url, [&](const uint8_t *data, size_t size) {
        result.body.append(reinterpret_cast<const char *>(data), size);
        return true;
    }, result.failure, cancel);
    return result;
}

std::string described(const Result &result) {
    return std::string(result.ok ? "succeeded" : "failed") + " (reason \"" + result.failure.reason +
           "\", retry_after " + std::to_string(result.failure.retry_after) + ", " +
           std::to_string(result.body.size()) + " bytes)";
}

/* Each check that both transports must pass alike. */
template <typename Get>
void common_checks(const std::string &kind, const std::string &base, Get get) {
    for (const char *path : {"/ok", "/moved"}) {
        const Result result = get(base + path);
        check(result.ok && result.body == kOkBody, kind + " " + path + " returns the body", described(result));
    }
    const Result missing = get(base + "/missing");
    check(!missing.ok && missing.failure.reason == "Server error 404", kind + " /missing fails with Server error 404",
          described(missing));
    const Result busy = get(base + "/busy");
    check(!busy.ok && busy.failure.reason == "Server error 503" && busy.failure.retry_after == 7,
          kind + " /busy fails with retry_after 7", described(busy));
}

/* The request transport (FORK-136): any method's answer with its status,
 * under the caller's User-Agent. */
struct Answer {
    bool ok = false;
    efd::Failure failure;
    long status = 0;
    std::string body;
};

Answer ask(const efd::RequestTransport &transport, const efd::Request &request) {
    Answer answer;
    efd::Response response;
    std::atomic<bool> cancel{false};
    answer.ok = transport(request, response, answer.failure, cancel);
    answer.status = response.status;
    answer.body.assign(response.body.begin(), response.body.end());
    return answer;
}

std::string described(const Answer &answer) {
    return std::string(answer.ok ? "answered" : "failed") + " (status " + std::to_string(answer.status) +
           ", reason \"" + answer.failure.reason + "\", body \"" + answer.body.substr(0, 120) + "\")";
}

/* Starts CALL (which takes the cancel flag) on a thread, sets the flag after
 * a moment and requires the call to end within kCancelLimit. A call that
 * never ends stops the whole test: the thread cannot be joined. */
template <typename Call>
void cancel_check(const std::string &name, Call call) {
    std::atomic<bool> cancel{false};
    auto done = std::async(std::launch::async, [&] { return call(cancel); });
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const auto set = std::chrono::steady_clock::now();
    cancel = true;
    if (done.wait_for(kCancelLimit) != std::future_status::ready) {
        std::printf("FAIL: %s: still running 2 s after the cancel\n", name.c_str());
        std::fflush(stdout);
        std::_Exit(1);
    }
    const bool ok = done.get();
    const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - set);
    check(!ok, name, "succeeded after " + std::to_string(took.count()) + " ms");
}

void request_checks(const efd::RequestTransport &transport, const std::string &base, const std::string &closed) {
    const std::string agent = "IronSights/1 (Harness) test/1.0";
    const std::string form = "r=echo&u=tester&n=1%202";
    efd::Request post;
    post.url = base + "/echo";
    post.user_agent = agent;
    post.post = true;
    post.body = form;
    post.content_type = "application/x-www-form-urlencoded";
    const Answer posted = ask(transport, post);
    check(posted.ok && posted.status == 200 &&
              posted.body == "POST\n" + agent + "\napplication/x-www-form-urlencoded\n" + form,
          "request POST /echo carries the method, agent, type and body", described(posted));

    efd::Request empty = post;
    empty.body.clear();
    const Answer bare = ask(transport, empty);
    check(bare.ok && bare.status == 200 && bare.body == "POST\n" + agent + "\napplication/x-www-form-urlencoded\n",
          "request POST /echo with no body is still a POST", described(bare));

    efd::Request get;
    get.url = base + "/echo";
    get.user_agent = agent;
    const Answer got = ask(transport, get);
    check(got.ok && got.status == 200 && got.body == "GET\n" + agent + "\n\n", "request GET /echo carries the agent",
          described(got));

    efd::Request refused = post;
    refused.url = base + "/refused";
    const Answer denied = ask(transport, refused);
    check(denied.ok && denied.status == 401 && denied.body == "{\"Success\":false}",
          "request POST /refused answers with status 401 and its body", described(denied));

    get.url = base + "/missing";
    const Answer missing = ask(transport, get);
    check(missing.ok && missing.status == 404, "request GET /missing answers with status 404", described(missing));

    get.url = closed;
    const Answer none = ask(transport, get);
    check(!none.ok && none.failure.reason == "No connection", "request to a closed port fails with No connection",
          described(none));

    cancel_check("request /slow ends within 2 s of the cancel", [&](const std::atomic<bool> &cancel) {
        efd::Request slow;
        slow.url = base + "/slow";
        slow.user_agent = agent;
        efd::Response response;
        efd::Failure failure;
        return transport(slow, response, failure, cancel);
    });
}

/* A port on 127.0.0.1 that nothing listens on: bound, read and closed. */
int closed_port() {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof(address);
    if (fd < 0 || bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
        getsockname(fd, reinterpret_cast<sockaddr *>(&address), &size) != 0) {
        std::perror("closed port");
        std::exit(1);
    }
    close(fd);
    return ntohs(address.sin_port);
}

#if !defined(__APPLE__)
/* Whether this host has a libcurl the Linux transport could load. */
bool host_has_libcurl() {
    for (const char *name : {"libcurl.so.4", "libcurl-gnutls.so.4"}) {
        if (void *lib = dlopen(name, RTLD_NOW | RTLD_LOCAL)) {
            dlclose(lib);
            return true;
        }
    }
    return false;
}
#endif

}  // namespace

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: %s http://127.0.0.1:PORT\n", argv[0]);
        return 2;
    }
    const std::string base = argv[1];
    const efd::Transport transport = efd::platform_transport();
    const efd::StreamTransport streamer = efd::platform_stream_transport();
    const efd::RequestTransport requester = efd::platform_request_transport();
    if (!transport || !streamer || !requester) {
#if defined(__APPLE__)
        check(false, "macOS has every transport", "a transport is empty");
#else
        check(!transport && !streamer && !requester && !host_has_libcurl(),
              "no libcurl here, and every transport is empty",
              "only one transport is empty, or libcurl loads and a transport is empty anyway");
        if (failures == 0) std::printf("test_http_transport: this host has no libcurl; required every transport empty\n");
#endif
        return failures == 0 ? 0 : 1;
    }

    common_checks("fetch", base, [&](const std::string &url) { return fetch(transport, url); });
    common_checks("stream", base, [&](const std::string &url) { return stream(streamer, url); });

    const Result big_fetch = fetch(transport, base + "/big");
    check(!big_fetch.ok && big_fetch.failure.reason == "File too large", "fetch /big fails with File too large",
          described(big_fetch));
    const Result big_stream = stream(streamer, base + "/big");
    std::string expected_big;
    for (size_t i = 0; i < kBigSize; i++) expected_big.push_back(char(i & 0xff));
    check(big_stream.ok && big_stream.body == expected_big, "stream /big arrives whole", described(big_stream));

    cancel_check("fetch /slow ends within 2 s of the cancel", [&](const std::atomic<bool> &cancel) {
        std::vector<uint8_t> out;
        efd::Failure failure;
        return transport(base + "/slow", out, failure, cancel);
    });
    cancel_check("stream /slow ends within 2 s of the cancel", [&](const std::atomic<bool> &cancel) {
        efd::Failure failure;
        return streamer(base + "/slow", [](const uint8_t *, size_t) { return true; }, failure, cancel);
    });

    const std::string closed = "http://127.0.0.1:" + std::to_string(closed_port()) + "/ok";
    const Result refused_fetch = fetch(transport, closed);
    check(!refused_fetch.ok && refused_fetch.failure.reason == "No connection", "fetch to a closed port fails with No connection",
          described(refused_fetch));
    const Result refused_stream = stream(streamer, closed);
    check(!refused_stream.ok && refused_stream.failure.reason == "No connection",
          "stream to a closed port fails with No connection", described(refused_stream));
    request_checks(requester, base, closed);
    return failures == 0 ? 0 : 1;
}
