/* ROM-free test of the install's own HD prefetch list (FORK-130,
 * port/fast3d/hd_texture_prefetch.cpp): an image a stage reads in play is
 * written down and read with that stage's next load. Run by
 * test_hd_textures.sh with the fixture pack's folder and a scratch folder. */
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>

#include "hd_texture_prefetch.h"

extern "C" {
/* The shipped list, which the game embeds: none here. */
extern const unsigned char hd_stage_prefetch_json[] = "{\"stages\": {}}";
extern const size_t hd_stage_prefetch_json_size = sizeof(hd_stage_prefetch_json) - 1;
}

namespace {
int g_failed = 0;

void expect(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        g_failed++;
    }
}

bool everything_downloaded(const std::filesystem::path &) { return true; }

std::string text_of(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

/* The worker writes the line a moment after learn(): wait for it. */
std::string text_when(const std::string &path, size_t bytes) {
    for (int tries = 0; tries < 200 && text_of(path).size() < bytes; tries++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return text_of(path);
}
}  // namespace

int main(int argc, char **argv) {
    using namespace hd_textures;
    if (argc != 3) return 2;
    const std::string list = std::string(argv[2]) + "/hd_prefetch.txt";

    /* The line's form, and what is refused. */
    const Key runway{0x1234000A, 0, 3, 1};
    expect(prefetch::learned_line(33, runway) == "33 1234000A#3#1#00000000\n", "a line is the stage and the key");
    int stage = -1;
    Key key;
    expect(prefetch::parse_learned_line("33 1234000A#3#1#00000000", stage, key) && stage == 33
           && key.texture == 0x1234000A && key.palette == 0 && key.format == 3 && key.size == 1,
           "a line reads back");
    expect(!prefetch::parse_learned_line("1234000A#3#1#00000000", stage, key), "a line with no stage is refused");
    expect(!prefetch::parse_learned_line("x3 1234000A#3#1#00000000", stage, key), "a stage is digits");
    expect(!prefetch::parse_learned_line("33 nonsense", stage, key), "a key is a key");
    expect(!prefetch::parse_learned_line("", stage, key), "an empty line is refused");

    /* The fixture's pack: A is an effect, read with every stage; D is drawn
     * for a native texture of Runway's folder (group 3), which Dam's load
     * (stage 33, group 1 and the effects) does not read. */
    const std::string sources = R"({"textures": ["GOLDENEYE/Areas/A/GOLDENEYE#AAAA0001#3#1_all.png"]})";
    const std::string remaps = R"({"remaps": [
        {"pack_key": [3722248196, 0, 3, 1], "native_key": [305397770, 0, 3, 1],
         "source": "GOLDENEYE/Areas/Mission 03 - Runway/GOLDENEYE#DDDD0004#3#1_all.png"},
        {"pack_key": [2863267841, 0, 3, 1], "native_key": [305397772, 0, 3, 1],
         "source": "GOLDENEYE/Areas/A/GOLDENEYE#AAAA0001#3#1_all.png"}]})";
    Scope scope;
    expect(parse_scope({sources}, {remaps}, scope), "the scope parses");
    Pack pack;
    pack.index(argv[1], scope, everything_downloaded);
    const Entry *effect = pack.find(Key{0xAAAA0001, 0, 3, 1});
    const Entry *other = pack.find(runway);
    const Key twin{0x1234000C, 0, 3, 1};
    const Entry *second = pack.find(twin);
    expect(effect && other && other->group == 3, "the fixture has an effect and another folder's image");
    expect(second && prefetch::name_of(*second) == prefetch::name_of(*effect),
           "and a second native texture drawn with the effect's image");
    if (g_failed) return 1;

    prefetch::learned_path(list);
    prefetch::index_ready(pack.downloads(), 1);
    prefetch::request_stage(33);
    expect(prefetch::wait(5000), "the stage's images are read");
    Image image;
    expect(prefetch::find(*other, image) == prefetch::State::none, "another folder's image is not read with the load");
    /* The effect's image goes to its first texture; the second finds it gone. */
    expect(prefetch::find(*effect, image) == prefetch::State::ready, "the load's image goes to its texture");
    expect(prefetch::find(*second, image) == prefetch::State::none, "a second texture finds the image handed over");
    expect(!prefetch::learn(runway), "nothing is learned before the stage's textures are known whole");

    /* Read in play: written down, once in a visit. */
    prefetch::trust(true);
    expect(prefetch::learn(runway), "an image read in play is learned");
    expect(!prefetch::learn(runway), "it is learned once in a visit");
    expect(text_when(list, 25) == "33 1234000A#3#1#00000000\n", "the list has its line, written by a worker");
    expect(prefetch::learn(twin), "a second texture for an image the load read is learned");
    expect(text_when(list, 50) == "33 1234000A#3#1#00000000\n33 1234000C#3#1#00000000\n", "and has its line");

    /* The stage's next load, in this run: read with the rest, and the
     * effect's image is handed over twice. */
    prefetch::request_stage(33);
    expect(prefetch::wait(5000), "the stage's images are read again");
    expect(prefetch::find(*other, image) == prefetch::State::ready && image.width > 0,
           "the learned image is read with the load");
    prefetch::trust(false);
    expect(!prefetch::learn(runway), "nothing is learned once a texture of the stage's has been lost");
    prefetch::trust(true);
    Image first, again;
    expect(prefetch::find(*effect, first) == prefetch::State::ready
           && prefetch::find(*second, again) == prefetch::State::ready && again.rgba == first.rgba
           && !first.rgba.empty(), "an image two textures draw is handed over twice");
    expect(prefetch::find(*effect, image) == prefetch::State::none, "and no more than that");

    /* As a load ends, the same count comes with the image. */
    prefetch::request_stage(33);
    expect(prefetch::wait(5000), "the stage's images are read a third time");
    {
        std::string name;
        unsigned copies = 0, twice = 0, images = 0;
        while (prefetch::take_ready(name, image, copies)) {
            ++images;
            expect(copies == (name == prefetch::name_of(*effect) ? 2u : 1u), "each image comes with its count");
            if (copies == 2) ++twice;
        }
        expect(images >= 2 && twice == 1, "one image of the stage's is drawn by two textures");
    }

    /* Another stage does not take it; and no list, no learning. */
    prefetch::request_stage(34);
    expect(prefetch::wait(5000), "another stage's images are read");
    expect(prefetch::find(*other, image) == prefetch::State::none, "another stage does not read it");
    expect(prefetch::learn(runway), "that stage learns it for itself");
    expect(text_when(list, 75) == "33 1234000A#3#1#00000000\n33 1234000C#3#1#00000000\n34 1234000A#3#1#00000000\n",
           "each stage has its line");
    prefetch::learned_path("");
    prefetch::request_stage(20);
    expect(prefetch::wait(5000), "a third stage's images are read");
    expect(!prefetch::learn(runway), "with no list nothing is learned");

    if (g_failed) return 1;
    std::printf("hd prefetch: the install's own list passes\n");
    return 0;
}
