// ROM-free checks for the Enhanced fonts' download engine (FORK-052, FONT-3)
// with a fake transport: fetching, keeping valid files, checksum refusal,
// cancel, failure, a busy server's backoff, removal, URL encoding, and up to
// ten fetches at once. No network, pack art or real waiting.
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
#include <filesystem>
#include <string>
#include <vector>

#include "../../port/fast3d/enhanced_fonts_download.h"
#include "../../port/fast3d/third_party/picosha2/picosha2.h"

namespace fs = std::filesystem;
using namespace enhanced_fonts_download;
using enhanced_font_masks::PackFile;

namespace {

struct Fixture {
    std::vector<std::string> bodies, hashes, paths;
    std::vector<PackFile> files;
    fs::path dir;

    Fixture() {
        bodies = {"first file", "second, longer file", "third"};
        paths = {"Bank Gothic/Upper Case/GOLDENEYE#AAAA#4#1_rgb.png", "Bank Gothic/Misc/GOLDENEYE#BBBB#4#1_rgb.png",
                 "Zurich Bold/Misc/GOLDENEYE#CCCC#4#1_rgb.png"};
        finish();
    }
    /* count files with codes D000, D001, ... */
    explicit Fixture(int count) {
        for (int i = 0; i < count; i++) {
            char code[8];
            std::snprintf(code, sizeof(code), "D%03d", i);
            bodies.push_back(std::string("file ") + code);
            paths.push_back(std::string("Zurich Bold/Misc/GOLDENEYE#") + code + "#4#1_rgb.png");
        }
        finish();
    }
    void finish() {
        for (const auto &body : bodies) hashes.push_back(picosha2::hash256_hex_string(body));
        for (size_t i = 0; i < bodies.size(); i++) {
            files.push_back({0, char('A' + i), paths[i].c_str(), uint32_t(bodies[i].size()), hashes[i].c_str()});
        }
        dir = fs::temp_directory_path() / "enhanced_fonts_download_test" / "Data" / "FontPacks" / "gepd";
        fs::remove_all(dir.parent_path().parent_path());
    }
    ~Fixture() { fs::remove_all(dir.parent_path().parent_path()); }

    /* Serves each file's body by its URL's ending; counts the calls. */
    Transport serving(std::atomic<int> &calls, bool corrupt = false) {
        return [this, &calls, corrupt](const std::string &url, std::vector<uint8_t> &out, Failure &, const std::atomic<bool> &) {
            calls++;
            for (size_t i = 0; i < files.size(); i++) {
                const std::string name = enhanced_font_masks::file_name(files[i]);
                const std::string encoded = name.substr(0, name.find('#')) + "%23";
                if (url.find(encoded) != std::string::npos && url.find(name.substr(name.find('#') + 1, 4)) != std::string::npos) {
                    out.assign(bodies[i].begin(), bodies[i].end());
                    if (corrupt) out[0] ^= 1;
                    return true;
                }
            }
            return false;
        };
    }
};

/* Records the waits install asks for instead of sleeping. */
Wait recording(std::vector<int> &waits) {
    return [&waits](int seconds, std::atomic<int> &, const std::atomic<bool> &cancel) {
        waits.push_back(seconds);
        return !cancel;
    };
}

void test_url() {
    Fixture f;
    const std::string url = file_url("https://example.test/", f.files[0]);
    assert(url == "https://example.test/GoldenEye%20Texture%20Pack/Bank%20Gothic/Upper%20Case/GOLDENEYE%23AAAA%234%231_rgb.png");
    assert(default_base() == "https://raw.githubusercontent.com/Graslu/GEPDTexturePacks/ca06e063f5b985cf59b1ed7a01d03ba3cf86ec63/");
}

void test_install_and_keep() {
    Fixture f;
    std::atomic<bool> cancel{false};
    Progress progress;
    std::atomic<int> calls{0};
    Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), f.serving(calls), cancel, progress);
    assert(o.result == Result::Done && progress.done == 3 && calls == 3);
    assert(fs::exists(f.dir / "SOURCE.txt") && !fs::exists(f.dir / "GOLDENEYE#AAAA#4#1_rgb.png.part"));
    assert(count_valid(f.files.data(), f.files.size(), f.dir.string()) == 3);

    calls = 0;
    progress.done = 0;
    o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), f.serving(calls), cancel, progress);
    assert(o.result == Result::Done && progress.done == 3 && calls == 0);  // every file was already valid

    remove_files(f.files.data(), f.files.size(), f.dir.string());
    assert(count_valid(f.files.data(), f.files.size(), f.dir.string()) == 0 && !fs::exists(f.dir / "SOURCE.txt"));
}

void test_refuses_mismatch() {
    Fixture f;
    std::atomic<bool> cancel{false};
    Progress progress;
    std::atomic<int> calls{0};
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), f.serving(calls, true),
                              cancel, progress);
    assert(o.result == Result::Failed && o.error == "A file did not match" && progress.done == 0);
    assert(count_valid(f.files.data(), f.files.size(), f.dir.string()) == 0);
    assert(!fs::exists(f.dir / enhanced_font_masks::file_name(f.files[0])));
}

void test_cancel_and_failure() {
    Fixture f;
    std::atomic<bool> cancel{false};
    Progress progress;
    std::vector<int> waits;
    const Transport cancelling = [&cancel](const std::string &, std::vector<uint8_t> &, Failure &, const std::atomic<bool> &) {
        cancel = true;
        return false;
    };
    Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), cancelling, cancel, progress);
    assert(o.result == Result::Cancelled);

    cancel = false;
    const Transport offline = [](const std::string &, std::vector<uint8_t> &, Failure &failure, const std::atomic<bool> &) {
        failure.reason = "No connection";
        return false;
    };
    o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), offline, cancel, progress,
                recording(waits));
    assert(o.result == Result::Failed && o.error == "No connection" && waits.empty());  // not busy: no retry
}

/* Busy answers (429 and the like) for the first `busy` calls, then the files;
 * retry_after is what each busy answer names (0 = nothing). */
Transport busy_then_serving(Fixture &f, int busy, int retry_after, std::atomic<int> &calls, std::atomic<int> &served) {
    const Transport serve = f.serving(served);
    return [serve, busy, retry_after, &calls](const std::string &url, std::vector<uint8_t> &out, Failure &failure,
                                              const std::atomic<bool> &cancel) {
        if (++calls <= busy) {
            failure.reason = "Server error 429";
            failure.retry_after = retry_after;
            return false;
        }
        return serve(url, out, failure, cancel);
    };
}

/* One fetch at a time, as before the owner's ten (2026-12-10): each busy
 * answer is a try of its own. */
void test_busy_server() {
    std::atomic<bool> cancel{false};
    {   // no Retry-After: 2, 4 and 8 seconds, then the download carries on
        Fixture f;
        Progress progress;
        std::vector<int> waits;
        std::atomic<int> calls{0}, served{0};
        const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                                  busy_then_serving(f, 3, 0, calls, served), cancel, progress, recording(waits), 1);
        assert(o.result == Result::Done && progress.done == 3 && served == 3);
        assert((waits == std::vector<int>{2, 4, 8}));
    }
    {   // the server's own wait is used as given
        Fixture f;
        Progress progress;
        std::vector<int> waits;
        std::atomic<int> calls{0}, served{0};
        const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                                  busy_then_serving(f, 2, 7, calls, served), cancel, progress, recording(waits), 1);
        assert(o.result == Result::Done && (waits == std::vector<int>{7, 7}));
    }
    {   // still busy after five tries: give up, nothing written
        Fixture f;
        Progress progress;
        std::vector<int> waits;
        std::atomic<int> calls{0}, served{0};
        const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                                  busy_then_serving(f, 100, 0, calls, served), cancel, progress, recording(waits), 1);
        assert(o.result == Result::Failed && o.error == "GitHub busy" && calls == 5);
        assert((waits == std::vector<int>{2, 4, 8, 16}) && progress.done == 0);
    }
    {   // a wait over a minute gives up at once rather than stalling the page
        Fixture f;
        Progress progress;
        std::vector<int> waits;
        std::atomic<int> calls{0}, served{0};
        const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                                  busy_then_serving(f, 1, 120, calls, served), cancel, progress, recording(waits), 1);
        assert(o.result == Result::Failed && o.error == "GitHub busy" && waits.empty());
    }
    {   // cancelled during the wait
        Fixture f;
        Progress progress;
        std::atomic<int> calls{0}, served{0};
        const Wait cancelled = [&cancel](int, std::atomic<int> &, const std::atomic<bool> &) {
            cancel = true;
            return false;
        };
        const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                                  busy_then_serving(f, 1, 0, calls, served), cancel, progress, cancelled, 1);
        assert(o.result == Result::Cancelled && served == 0);
        cancel = false;
    }
}

/* A transport that holds each fetch briefly, counting how many run at once. */
Transport counting(Fixture &f, std::atomic<int> &calls, std::atomic<int> &active, std::atomic<int> &most) {
    const Transport serve = f.serving(calls);
    return [serve, &active, &most](const std::string &url, std::vector<uint8_t> &out, Failure &failure,
                                   const std::atomic<bool> &cancel) {
        const int now = ++active;
        int seen = most.load();
        while (now > seen && !most.compare_exchange_weak(seen, now)) {
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        const bool ok = serve(url, out, failure, cancel);
        --active;
        return ok;
    };
}

void test_fetches_ten_at_once() {
    // Arrange
    Fixture f(25);
    std::atomic<bool> cancel{false};
    Progress progress;
    std::atomic<int> calls{0}, active{0}, most{0};

    // Act
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                              counting(f, calls, active, most), cancel, progress);

    // Assert
    assert(o.result == Result::Done && progress.done == 25 && calls == 25);
    assert(most == 10 && kParallelFetches == 10);
    assert(count_valid(f.files.data(), f.files.size(), f.dir.string()) == 25);
}

void test_busy_answers_together_wait_once() {
    // Arrange: all three first fetches answer busy at once
    Fixture f;
    std::atomic<bool> cancel{false};
    Progress progress;
    std::vector<int> waits;
    std::atomic<int> calls{0}, served{0};

    // Act
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                              busy_then_serving(f, 3, 0, calls, served), cancel, progress, recording(waits));

    // Assert: one wait for the three, then the files
    assert(o.result == Result::Done && progress.done == 3 && served == 3);
    assert((waits == std::vector<int>{2}));
}

void test_a_failure_waits_for_fetches_in_flight() {
    // Arrange: one file is refused while the others are still being fetched
    Fixture f(12);
    std::atomic<bool> cancel{false};
    Progress progress;
    std::atomic<int> calls{0}, active{0}, most{0};
    const Transport counted = counting(f, calls, active, most);
    const Transport refusing = [counted](const std::string &url, std::vector<uint8_t> &out, Failure &failure,
                                             const std::atomic<bool> &c) {
        if (url.find("D005") != std::string::npos) {
            failure.reason = "No connection";
            return false;
        }
        return counted(url, out, failure, c);
    };

    // Act
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), refusing,
                              cancel, progress);

    // Assert: no fetch outlives install, and no temporary is left
    assert(o.result == Result::Failed && o.error == "No connection" && active == 0);
    for (const auto &entry : fs::directory_iterator(f.dir)) assert(entry.path().extension() != ".part");
}

void test_installer_hands_out_fetches_in_any_order() {
    // Arrange: the browser's form, two at a time
    Fixture f;
    Progress progress;
    Installer installer("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), progress, 2);
    const auto body = [&f](size_t i) { return std::vector<uint8_t>(f.bodies[i].begin(), f.bodies[i].end()); };

    // Act / Assert
    const Installer::Step a = installer.next();
    const Installer::Step b = installer.next();
    assert(a.kind == Installer::Step::Kind::Fetch && b.kind == Installer::Step::Kind::Fetch && a.file != b.file);
    assert(installer.next().kind == Installer::Step::Kind::Pending);
    installer.fetched(b.file, true, body(b.file), Failure());
    const Installer::Step c = installer.next();
    assert(c.kind == Installer::Step::Kind::Fetch && c.file != a.file && c.file != b.file);
    installer.fetched(c.file, true, body(c.file), Failure());
    assert(installer.next().kind == Installer::Step::Kind::Pending);
    installer.fetched(a.file, true, body(a.file), Failure());
    assert(installer.next().kind == Installer::Step::Kind::Finished && installer.outcome().result == Result::Done);
    assert(progress.done == 3 && fs::exists(f.dir / "SOURCE.txt"));
}

/* Steps an Installer by hand, two or three fetches at once: the busy rules
 * for answers that arrive together. */
std::vector<uint8_t> body_of(const Fixture &f, size_t i) {
    return std::vector<uint8_t>(f.bodies[i].begin(), f.bodies[i].end());
}

Failure busy_answer(int retry_after) {
    Failure failure;
    failure.reason = "Server error 429";
    failure.retry_after = retry_after;
    return failure;
}

void test_a_round_waits_for_its_longest_retry_after() {
    // Arrange: three fetches out at once
    Fixture f;
    Progress progress;
    Installer installer("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), progress, 3);
    const size_t a = installer.next().file, b = installer.next().file, c = installer.next().file;

    // Act: each busy answer names its own wait, the longest second
    installer.fetched(a, false, {}, busy_answer(3));
    installer.fetched(b, false, {}, busy_answer(9));
    installer.fetched(c, false, {}, busy_answer(0));
    const Installer::Step step = installer.next();

    // Assert
    assert(step.kind == Installer::Step::Kind::Wait && step.seconds == 9);
}

void test_a_later_wait_over_a_minute_gives_up() {
    // Arrange
    Fixture f;
    Progress progress;
    Installer installer("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), progress, 2);
    const size_t a = installer.next().file, b = installer.next().file;

    // Act
    installer.fetched(a, false, {}, busy_answer(5));
    installer.fetched(b, false, {}, busy_answer(120));
    const Installer::Step step = installer.next();

    // Assert
    assert(step.kind == Installer::Step::Kind::Finished && installer.outcome().error == "GitHub busy");
}

void test_a_success_after_a_busy_answer_keeps_the_backoff() {
    // Arrange: two at once; the first round has one busy answer and one file
    Fixture f;
    Progress progress;
    Installer installer("https://example.test/", f.files.data(), f.files.size(), f.dir.string(), progress, 2);
    const size_t a = installer.next().file, b = installer.next().file;
    installer.fetched(a, false, {}, busy_answer(0));
    installer.fetched(b, true, body_of(f, b), Failure());
    assert(installer.next().seconds == 2);
    installer.waited();
    const size_t again = installer.next().file, c = installer.next().file;

    // Act: busy again in the next round
    installer.fetched(again, false, {}, busy_answer(0));
    installer.fetched(c, true, body_of(f, c), Failure());
    const Installer::Step step = installer.next();

    // Assert: the wait doubled; the file served beside the busy answer did not reset it
    assert(step.kind == Installer::Step::Kind::Wait && step.seconds == 4);
}

/* Fetches that ignore cancel and hang until released, as a blocking WinHTTP
 * read does until its timeout; `fail` names a file refused once `hang` others
 * are hanging (empty: none). */
Transport hanging(Fixture &f, const char *fail, int hang, std::atomic<int> &hung, std::atomic<bool> &release,
                  std::atomic<int> &served) {
    const Transport serve = f.serving(served);
    return [serve, fail, hang, &hung, &release](const std::string &url, std::vector<uint8_t> &out, Failure &failure,
                                                const std::atomic<bool> &cancel) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        if (fail[0] != '\0' && url.find(fail) != std::string::npos) {
            while (hung < hang && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
            failure.reason = "No connection";
            return false;
        }
        hung++;
        while (!release && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        hung--;
        return serve(url, out, failure, cancel);
    };
}

void test_a_failure_is_settled_before_fetches_in_flight_end() {
    // Arrange: D000 is refused while the other three hang
    Fixture f(4);
    std::atomic<bool> cancel{false}, release{false};
    std::atomic<int> hung{0}, served{0};
    Progress progress;
    Outcome settled;
    int hung_when_settled = -1;
    const Settled on_settled = [&](const Outcome &outcome) {
        settled = outcome;
        hung_when_settled = hung;
        release = true;
    };

    // Act
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                              hanging(f, "D000", 3, hung, release, served), cancel, progress, sleeping_wait(), 4,
                              on_settled);

    // Assert: the failure was told while the three still hung; none outlives install
    assert(settled.result == Result::Failed && settled.error == "No connection" && hung_when_settled == 3);
    assert(o.result == Result::Failed && hung == 0);
}

void test_a_cancel_is_settled_before_fetches_in_flight_end() {
    // Arrange: every fetch hangs; the player cancels once two are out
    Fixture f(2);
    std::atomic<bool> cancel{false}, release{false};
    std::atomic<int> hung{0}, served{0};
    Progress progress;
    Outcome settled{Result::Done, ""};
    int hung_when_settled = -1;
    const Settled on_settled = [&](const Outcome &outcome) {
        settled = outcome;
        hung_when_settled = hung;
        release = true;
    };
    std::thread player([&] {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (hung < 2 && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
        cancel = true;
    });

    // Act
    const Outcome o = install("https://example.test/", f.files.data(), f.files.size(), f.dir.string(),
                              hanging(f, "", 0, hung, release, served), cancel, progress, sleeping_wait(), 2,
                              on_settled);
    player.join();

    // Assert
    assert(settled.result == Result::Cancelled && hung_when_settled == 2);
    assert(o.result == Result::Cancelled && hung == 0);
}

void test_sleeping_wait_counts_down() {
    std::atomic<bool> cancel{false};
    std::atomic<int> waiting{0};
    const Wait wait = sleeping_wait();
    assert(wait(1, waiting, cancel) && waiting == 0);
    cancel = true;
    assert(!wait(30, waiting, cancel) && waiting == 0);  // returns at once when cancelled
}

}  // namespace

int main() {
    test_url();
    test_install_and_keep();
    test_refuses_mismatch();
    test_cancel_and_failure();
    test_busy_server();
    test_fetches_ten_at_once();
    test_busy_answers_together_wait_once();
    test_a_failure_waits_for_fetches_in_flight();
    test_installer_hands_out_fetches_in_any_order();
    test_a_round_waits_for_its_longest_retry_after();
    test_a_later_wait_over_a_minute_gives_up();
    test_a_success_after_a_busy_answer_keeps_the_backoff();
    test_a_failure_is_settled_before_fetches_in_flight_end();
    test_a_cancel_is_settled_before_fetches_in_flight_end();
    test_sleeping_wait_counts_down();
    std::printf("enhanced fonts download: ok\n");
    return 0;
}
