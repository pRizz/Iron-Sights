#ifndef PORT_ENHANCED_FONTS_DOWNLOAD_H
#define PORT_ENHANCED_FONTS_DOWNLOAD_H
/* The Enhanced fonts' download (FORK-052, font styles plan FONT-3). The
 * engine fetches each pinned file that is not already installed through a
 * transport, checks its size and SHA-256, writes it under a temporary name
 * and renames it into place, then writes SOURCE.txt. The menus' C API is in
 * port/include/port_enhanced_fonts.h. */
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "enhanced_font_masks.h"

namespace enhanced_fonts_download {

/* Why a fetch failed: a short reason and, when the server was busy (429,
 * 502, 503 or 504), the wait its Retry-After asked for in seconds (0 when it
 * named none). retry_after stays -1 for any other failure. */
struct Failure {
    std::string reason;
    int retry_after = -1;
};

/* Fetches url into out; false with a Failure otherwise. It should give up soon
 * after cancel is set. */
using Transport = std::function<bool(const std::string &url, std::vector<uint8_t> &out, Failure &failure,
                                     const std::atomic<bool> &cancel)>;

/* What install reports while it runs. */
struct Progress {
    std::atomic<int> done{0};     /* files verified */
    std::atomic<int> waiting{0};  /* seconds left before asking a busy server again; 0 = not waiting */
};

/* Waits seconds for a busy server, counting progress.waiting down; false once
 * cancel is set. */
using Wait = std::function<bool(int seconds, std::atomic<int> &waiting, const std::atomic<bool> &cancel)>;
/* The real wait: sleeps in short steps so cancel answers quickly. */
Wait sleeping_wait();

enum class Result { Done, Cancelled, Failed };

struct Outcome {
    Result result = Result::Failed;
    std::string error;
};
/* Told install()'s outcome as soon as it is known, before the fetches still
 * out have ended. */
using Settled = std::function<void(const Outcome &outcome)>;

/* The pinned files' URL at the pack's commit; base ends in '/'. */
std::string file_url(const std::string &base, const enhanced_font_masks::PackFile &file);
/* The pack's own repository at the pinned commit. */
std::string default_base();

/* Fetches at once (owner decision, 2026-12-10): the pack is 186 small files,
 * so a download one at a time spent most of its time waiting on each answer. */
constexpr int kParallelFetches = 10;

/* The download a step at a time, for a caller that cannot block (the browser
 * drives it a frame at a time); install() drives it with a blocking transport
 * and wait. Ask next() what to do and answer each Fetch with fetched() and a
 * Wait with waited(), in any order. Up to `parallel` fetches are out at once.
 * It keeps each valid file, verifies each fetched one, writes it as .part and
 * renames it into place, and writes SOURCE.txt last. A busy answer stops new
 * fetches until those out have answered, then asks for one wait for them all
 * and fetches the busy files again. */
class Installer {
  public:
    struct Step {
        /* Pending: nothing to start until a fetch out answers. */
        enum class Kind { Fetch, Wait, Pending, Finished };
        Kind kind = Kind::Finished;
        std::string url;  /* Fetch */
        size_t file = 0;  /* Fetch: the file to name in fetched() */
        int seconds = 0;  /* Wait */
    };

    Installer(std::string base, const enhanced_font_masks::PackFile *files, size_t count, std::string directory,
              Progress &progress, int parallel = kParallelFetches);
    /* What to do now: each Fetch is a new file; a Wait is asked again until
     * waited(). */
    Step next();
    /* The answer to the Fetch step for file. */
    void fetched(size_t file, bool ok, const std::vector<uint8_t> &data, const Failure &failure);
    /* The answer to a Wait step. */
    void waited();
    /* How it ended, once next() says Finished. */
    const Outcome &outcome() const { return outcome_; }

  private:
    void finish(Result result, std::string error);
    void busy(size_t file, const Failure &failure);
    Step fetch(size_t file);

    std::string base_, directory_;
    const enhanced_font_masks::PackFile *files_;
    size_t count_;
    Progress &progress_;
    int parallel_;
    size_t cursor_ = 0;          /* the next file not yet looked at */
    std::deque<size_t> retry_;   /* files a busy server turned away */
    std::vector<int> round_;     /* per file: the wait round its fetch began in */
    int in_flight_ = 0, round_now_ = 0;
    bool wait_due_ = false, waiting_ = false, finished_ = false;
    int attempt_ = 1, backoff_ = 0, wait_seconds_ = 0;
    Outcome outcome_;
};

/* Installs files[0..count) into directory: each one already valid is kept,
 * the others fetched and verified. progress.done is bumped per verified file.
 * While the server is busy a file is asked for again after the wait it names,
 * or after 2, 4, 8 and 16 seconds, five tries in all; busy answers that
 * arrive together wait once, for the longest Retry-After among them, and a
 * file served beside a busy answer does not shorten the next wait. A wait
 * over a minute, or a fifth busy answer, fails with "GitHub busy". Up to
 * `parallel` files are fetched at once, each on a thread of its own, so the
 * transport must be safe to call from several threads; no fetch outlives the
 * call, but `settled` is told the outcome before the fetches still out end. */
Outcome install(const std::string &base, const enhanced_font_masks::PackFile *files, size_t count,
                const std::string &directory, const Transport &transport, const std::atomic<bool> &cancel,
                Progress &progress, const Wait &wait = sleeping_wait(), int parallel = kParallelFetches,
                const Settled &settled = nullptr);
/* Deletes the pinned files, their temporaries and SOURCE.txt from directory. */
void remove_files(const enhanced_font_masks::PackFile *files, size_t count, const std::string &directory);
/* How many of the pinned files in directory are valid. */
int count_valid(const enhanced_font_masks::PackFile *files, size_t count, const std::string &directory);

/* This platform's blocking HTTPS transport, or an empty function when there
 * is none (no libcurl on Linux; the browser fetches through its own pump in
 * the menus' C API instead). */
Transport platform_transport();

/* Hands a body's bytes on as they arrive; false stops the transfer. */
using Sink = std::function<bool(const uint8_t *data, size_t size)>;
/* Streams url's body to sink, for one large file (the HD texture pack,
 * FORK-053): no size cap, and it gives up when the connection stalls rather
 * than after a fixed time. Failures are reported as for Transport. */
using StreamTransport =
    std::function<bool(const std::string &url, const Sink &sink, Failure &failure, const std::atomic<bool> &cancel)>;
/* The streaming form of platform_transport(); empty where there is none. */
StreamTransport platform_stream_transport();

/* One request whose answer the caller reads itself (RetroAchievements,
 * FORK-136): a GET, or a POST when post is set, sent with the caller's own
 * User-Agent. */
struct Request {
    std::string url;
    std::string user_agent;    /* empty: the transports' own "IronSights" */
    bool post = false;
    std::string body;          /* POST: the form data */
    std::string content_type;  /* POST: empty means application/x-www-form-urlencoded */
};
/* The server's answer, whatever its status. */
struct Response {
    long status = 0;
    std::vector<uint8_t> body;
};
/* Sends request and fills response with the server's status and body (up to
 * 8 MiB); true once a server answered, even with an error status. False, with
 * a Failure, when none did. It should give up soon after cancel is set. */
using RequestTransport = std::function<bool(const Request &request, Response &response, Failure &failure,
                                            const std::atomic<bool> &cancel)>;
/* This platform's RequestTransport; empty where there is none (Apple TV and
 * the browser have no request form yet). */
RequestTransport platform_request_transport();

}  // namespace enhanced_fonts_download
#endif
