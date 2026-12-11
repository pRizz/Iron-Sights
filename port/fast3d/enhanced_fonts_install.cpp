/* install(): the Enhanced fonts' download driven with a blocking transport,
 * up to kParallelFetches files at once on threads of its own (FORK-052). The
 * Installer it drives is in enhanced_fonts_download.cpp. */
#include "enhanced_fonts_download.h"

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>

namespace enhanced_fonts_download {

namespace {

/* install()'s fetching threads: `parallel` workers take the Installer's
 * fetches from a queue and hand the answers back; the Installer never has
 * more out than there are workers. */
class FetchPool {
  public:
    struct Answer {
        size_t file = 0;
        bool ok = false;
        std::vector<uint8_t> data;
        Failure failure;
    };

    FetchPool(int workers, const Transport &transport) : transport_(transport) {
        for (int i = 0; i < workers; i++) threads_.emplace_back([this] { work(); });
    }
    ~FetchPool() {
        stop();
        for (auto &thread : threads_) thread.join();
    }
    /* No more fetches start, and the transports are told to give up. */
    void stop() {
        {
            std::lock_guard<std::mutex> guard(lock_);
            stop_ = true;
        }
        changed_.notify_all();
    }
    void start(size_t file, std::string url) {
        {
            std::lock_guard<std::mutex> guard(lock_);
            jobs_.push_back({file, std::move(url)});
        }
        changed_.notify_all();
    }
    /* The answers so far, after up to a tenth of a second for the first. */
    std::deque<Answer> take() {
        std::unique_lock<std::mutex> guard(lock_);
        changed_.wait_for(guard, std::chrono::milliseconds(100), [this] { return !answers_.empty(); });
        std::deque<Answer> taken;
        taken.swap(answers_);
        return taken;
    }

  private:
    struct Job {
        size_t file;
        std::string url;
    };
    void work() {
        for (;;) {
            Job job;
            {
                std::unique_lock<std::mutex> guard(lock_);
                changed_.wait(guard, [this] { return stop_ || !jobs_.empty(); });
                if (stop_) return;
                job = std::move(jobs_.front());
                jobs_.pop_front();
            }
            Answer answer;
            answer.file = job.file;
            answer.ok = transport_(job.url, answer.data, answer.failure, stop_);
            {
                std::lock_guard<std::mutex> guard(lock_);
                answers_.push_back(std::move(answer));
            }
            changed_.notify_all();
        }
    }

    const Transport &transport_;
    std::mutex lock_;
    std::condition_variable changed_;
    std::deque<Job> jobs_;
    std::deque<Answer> answers_;
    std::atomic<bool> stop_{false};
    std::vector<std::thread> threads_;
};

}  // namespace

Outcome install(const std::string &base, const enhanced_font_masks::PackFile *files, size_t count,
                const std::string &directory, const Transport &transport, const std::atomic<bool> &cancel,
                Progress &progress, const Wait &wait, int parallel, const Settled &settled) {
    Installer installer(base, files, count, directory, progress, parallel);
    FetchPool pool(parallel > 0 ? parallel : 1, transport);  /* joined before the installer goes */
    /* The outcome is told before the pool waits for the fetches still out: a
     * transport that cannot be interrupted, WinHTTP's blocking reads, held a
     * failure or a cancel back for up to its timeouts, about 50 seconds. */
    const auto settle = [&pool, &settled](const Outcome &outcome) {
        pool.stop();
        if (settled) settled(outcome);
        return outcome;
    };
    /* Answers are read only once every fetch that can start has started, so
     * the files fetched together answer a busy server together. */
    for (;;) {
        if (cancel) return settle({Result::Cancelled, ""});
        const Installer::Step step = installer.next();
        switch (step.kind) {
        case Installer::Step::Kind::Finished:
            /* a fetch that failed because cancel was set is a cancel */
            if (cancel && installer.outcome().result == Result::Failed) return settle({Result::Cancelled, ""});
            return settle(installer.outcome());
        case Installer::Step::Kind::Wait:
            if (!wait(step.seconds, progress.waiting, cancel)) return settle({Result::Cancelled, ""});
            installer.waited();
            break;
        case Installer::Step::Kind::Fetch:
            pool.start(step.file, step.url);
            break;
        case Installer::Step::Kind::Pending:
            for (const auto &answer : pool.take()) installer.fetched(answer.file, answer.ok, answer.data, answer.failure);
            break;
        }
    }
}

}  // namespace enhanced_fonts_download
