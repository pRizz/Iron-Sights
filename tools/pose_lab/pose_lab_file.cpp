/* Pose Lab (FORK-113): the export file, which the lab also loads.
 *
 * The file is for a person and an agent to read: for each gun with a changed
 * figure it gives what changed (old and new, with the place the game keeps
 * it), every figure as the lab now has it, and the gun's table rows written
 * as C, ready to paste. Loading reads only the changed figures back. */
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "../../port/fast3d/third_party/picojson/picojson.h"
#include "port_pose_lab.h"

#ifdef GE_POSE_LAB_BUILD_STAMP
#include "port_buildinfo.h"
#endif

namespace {

/* The shortest plain decimal that reads back as the same float: 30, not
 * 3e+01. A figure too large or small for that keeps its exponent. */
std::string number(float value)
{
    char text[64];
    if (std::fabs(value) < 1e9f && (value == 0.0f || std::fabs(value) >= 1e-6f)) {
        for (int places = 0; places <= 9; places++) {
            std::snprintf(text, sizeof(text), "%.*f", places, (double)value);
            if (std::strtof(text, nullptr) == value) return std::strcmp(text, "-0") == 0 ? "0" : text;
        }
    }
    for (int digits = 1; digits <= 9; digits++) {
        std::snprintf(text, sizeof(text), "%.*g", digits, (double)value);
        if (std::strtof(text, nullptr) == value) break;
    }
    return text;
}

std::string c_number(float value)
{
    std::string text = number(value);
    if (text.find_first_of(".en") == std::string::npos) text += ".0";
    return text + "f";
}

std::string quoted(const std::string &text)
{
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out + "\"";
}

std::string json_figure(const PortPoseLabParamInfo &info, const float *values)
{
    if (info.flag) return values[0] != 0.0f ? "true" : "false";
    if (info.count == 1) return number(values[0]);
    std::string out = "[";
    for (int i = 0; i < info.count; i++) out += (i ? ", " : "") + number(values[i]);
    return out + "]";
}

std::string c_vector(const float *values)
{
    return "{ " + c_number(values[0]) + ", " + c_number(values[1]) + ", " + c_number(values[2]) + " }";
}

struct Row {
    const char *table;
    const char *file;
    int first, last; /* the figures the row holds */
};
const Row kRows[] = {
    { "sAdsGrips", "port/src/ads_hands.c", POSE_LAB_GRIP_TRIGGER, POSE_LAB_GRIP_SUPPORT },
    { "sAdsHipGrips", "port/src/ads_hands.c", POSE_LAB_HIP_SUPPORT, POSE_LAB_HIP_WRIST_WIDTH },
    { "sAdsPoses", "port/src/joy_port.c", POSE_LAB_SIGHT_HEIGHT, POSE_LAB_SIGHT_X },
};

bool row_known(const Row &row, int item)
{
    for (int param = row.first; param <= row.last; param++) {
        if (!portPoseLabKnown(item, param)) return false;
    }
    return true;
}

bool row_changed(const Row &row, int item)
{
    for (int param = row.first; param <= row.last; param++) {
        if (portPoseLabChanged(item, param)) return true;
    }
    return false;
}

std::string row_text(const Row &row, const PortPoseLabItem &item)
{
    const auto value = [&](int param) { return portPoseLabValue(item.id, param); };
    std::string out = std::string("{ ") + item.enumName + ", ";
    if (row.first == POSE_LAB_GRIP_TRIGGER) {
        out += c_vector(value(POSE_LAB_GRIP_TRIGGER)) + ", " + c_vector(value(POSE_LAB_GRIP_SUPPORT));
    } else if (row.first == POSE_LAB_HIP_SUPPORT) {
        out += c_vector(value(POSE_LAB_HIP_SUPPORT)) + ", " + c_number(value(POSE_LAB_HIP_CANT)[0]) + ", "
            + c_vector(value(POSE_LAB_HIP_ELBOW)) + ", " + (value(POSE_LAB_HIP_BEHIND)[0] != 0.0f ? "TRUE" : "FALSE") + ", "
            + c_number(value(POSE_LAB_HIP_TILT)[0]) + ", " + c_number(value(POSE_LAB_HIP_GIRTH)[0]) + ", "
            + c_number(value(POSE_LAB_HIP_WRIST_DEPTH)[0]) + ", " + c_number(value(POSE_LAB_HIP_WRIST_WIDTH)[0]);
    } else {
        out += c_number(value(POSE_LAB_SIGHT_HEIGHT)[0]) + ", " + c_number(value(POSE_LAB_SIGHT_DISTANCE)[0]) + ", "
            + c_number(value(POSE_LAB_SIGHT_PITCH)[0]) + ", " + c_number(value(POSE_LAB_SIGHT_X)[0]);
    }
    return out + " },";
}

void write_gun(std::ostringstream &out, const PortPoseLabItem &item)
{
    out << "    {\n      \"item\": " << quoted(item.enumName) << ",\n      \"id\": " << item.id
        << ",\n      \"name\": " << quoted(item.name) << ",\n      \"changed\": [";
    bool first = true;
    for (int param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        if (!portPoseLabChanged(item.id, param)) continue;
        const PortPoseLabParamInfo &info = *portPoseLabParamInfo(param);
        out << (first ? "\n" : ",\n") << "        { \"key\": " << quoted(info.key) << ", \"source\": " << quoted(info.source);
        if (portPoseLabKnown(item.id, param)) out << ", \"was\": " << json_figure(info, portPoseLabBase(item.id, param));
        out << ", \"now\": " << json_figure(info, portPoseLabValue(item.id, param)) << ", \"about\": " << quoted(info.help) << " }";
        first = false;
    }
    out << "\n      ],\n      \"rows\": [";
    first = true;
    for (const Row &row : kRows) {
        if (!row_known(row, item.id)) continue;
        out << (first ? "\n" : ",\n") << "        { \"table\": " << quoted(row.table) << ", \"file\": " << quoted(row.file)
            << ", \"changed\": " << (row_changed(row, item.id) ? "true" : "false") << ", \"row\": " << quoted(row_text(row, item)) << " }";
        first = false;
    }
    out << "\n      ],\n      \"figures\": {";
    first = true;
    for (int param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        if (!portPoseLabKnown(item.id, param) && !portPoseLabChanged(item.id, param)) continue;
        const PortPoseLabParamInfo &info = *portPoseLabParamInfo(param);
        out << (first ? "\n" : ",\n") << "        " << quoted(info.key) << ": " << json_figure(info, portPoseLabValue(item.id, param));
        first = false;
    }
    out << "\n      },\n      \"pictures\": [";
    for (int i = 0; i < portPoseLabShotCount(item.id); i++) out << (i ? ", " : "") << quoted(portPoseLabShotAt(item.id, i));
    out << "]\n    }";
}

/* A figure from the file: a number, a yes or no, or `count` numbers. */
bool read_figure(const picojson::value &value, const PortPoseLabParamInfo &info, float *out)
{
    if (info.count == 1) {
        if (value.is<bool>()) { out[0] = value.get<bool>() ? 1.0f : 0.0f; return true; }
        if (!value.is<double>()) return false;
        out[0] = (float)value.get<double>();
        return std::isfinite(out[0]);
    }
    if (!value.is<picojson::array>()) return false;
    const picojson::array &list = value.get<picojson::array>();
    if ((int)list.size() != info.count) return false;
    for (int i = 0; i < info.count; i++) {
        if (!list[i].is<double>()) return false;
        out[i] = (float)list[i].get<double>();
        if (!std::isfinite(out[i])) return false;
    }
    return true;
}

void say(char *message, int size, const std::string &text)
{
    if (message != nullptr && size > 0) std::snprintf(message, (size_t)size, "%s", text.c_str());
}

} // namespace

extern "C" int portPoseLabExport(const char *path, char *message, int size)
{
    const PortPoseLabView &view = *portPoseLabView();
    std::ostringstream out;
    int guns = 0;
    out << "{\n  \"tool\": \"pose-lab\",\n  \"schema\": 1,\n";
#ifdef GE_POSE_LAB_BUILD_STAMP
    out << "  \"build\": " << quoted(std::string(PORT_BUILD_STRING) + " " + PORT_BUILD_COMMIT + (PORT_BUILD_DIRTY ? " (dirty)" : "")) << ",\n";
#endif
    out << "  \"how_to_apply\": " << quoted("Each gun lists its changed figures with the place the game keeps them. "
        "For a table, replace the gun's row with the one in rows; a gun without a row in sAdsHipGrips gets a new one. "
        "arm.scale, elbow.* and ads.roll are rules in code, not rows: see each figure's about text. "
        "Follow scripts/port/pose_lab.md, the arm contracts in scripts/port/arm_rendering.md and AGENTS.md.") << ",\n";
    out << "  \"view\": { \"item\": " << quoted(portPoseLabItemById(view.item) ? portPoseLabItemById(view.item)->enumName : "")
        << ", \"wardrobe\": " << view.wardrobe << ", \"hip_arms\": " << (view.hipArms ? "true" : "false")
        << ", \"stock\": " << (view.stock ? "true" : "false") << ", \"blend\": " << number(view.blend)
        << ", \"orbit\": " << (view.orbit ? "true" : "false") << ", \"orbit_yaw\": " << number(view.yaw)
        << ", \"orbit_pitch\": " << number(view.pitch) << ", \"orbit_distance\": " << number(view.distance)
        << ", \"orbit_pan\": [" << number(view.panX) << ", " << number(view.panY) << "] },\n  \"guns\": [";
    for (int i = 0; i < portPoseLabItemCount(); i++) {
        const PortPoseLabItem &item = *portPoseLabItemAt(i);
        if (!portPoseLabItemChanged(item.id)) continue;
        out << (guns++ ? ",\n" : "\n");
        write_gun(out, item);
    }
    out << "\n  ]\n}\n";
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << out.str();
    file.close();
    if (!file) { say(message, size, std::string("Could not write ") + path); return 0; }
    say(message, size, "Exported " + std::to_string(guns) + (guns == 1 ? " gun to " : " guns to ") + path);
    return 1;
}

extern "C" int portPoseLabLoad(const char *path, char *message, int size)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) { say(message, size, std::string("No file at ") + path); return 0; }
    std::stringstream text;
    text << file.rdbuf();
    picojson::value root;
    const std::string error = picojson::parse(root, text.str());
    if (!error.empty() || !root.is<picojson::object>() || !root.get("guns").is<picojson::array>()) {
        say(message, size, std::string(path) + " is not a Pose Lab export" + (error.empty() ? "" : ": " + error));
        return 0;
    }
    int set = 0, skipped = 0, moved = 0, applied = 0;
    for (const picojson::value &gun : root.get("guns").get<picojson::array>()) {
        if (!gun.is<picojson::object>() || !gun.get("item").is<std::string>() || !gun.get("changed").is<picojson::array>()) { skipped++; continue; }
        const PortPoseLabItem *item = portPoseLabItemByEnum(gun.get("item").get<std::string>().c_str());
        if (item == nullptr) { skipped++; continue; }
        for (const picojson::value &change : gun.get("changed").get<picojson::array>()) {
            float now[3] = { 0.0f, 0.0f, 0.0f }, was[3];
            if (!change.is<picojson::object>() || !change.get("key").is<std::string>()) { skipped++; continue; }
            const int param = portPoseLabParamByKey(change.get("key").get<std::string>().c_str());
            if (param < 0 || !read_figure(change.get("now"), *portPoseLabParamInfo(param), now)) { skipped++; continue; }
            /* A figure the game now has, to the thousandth a table row is
             * written to: the export was applied. It stays the game's. */
            if (portPoseLabKnown(item->id, param)) {
                const float *base = portPoseLabBase(item->id, param);
                bool same = true;
                for (int i = 0; i < portPoseLabParamInfo(param)->count; i++) same = same && std::fabs(now[i] - base[i]) < 0.0006f;
                if (same) { portPoseLabReset(item->id, param); applied++; continue; }
            }
            /* A figure exported against another value than the game has now:
             * the table moved under the export. It is still set. */
            if (portPoseLabKnown(item->id, param) && read_figure(change.get("was"), *portPoseLabParamInfo(param), was)
                && std::memcmp(was, portPoseLabBase(item->id, param), sizeof(float) * portPoseLabParamInfo(param)->count) != 0) moved++;
            portPoseLabSet(item->id, param, now);
            set++;
        }
    }
    std::string result = "Loaded " + std::to_string(set) + (set == 1 ? " figure from " : " figures from ") + path;
    if (applied) result += "; " + std::to_string(applied) + " already in the game";
    if (skipped) result += "; " + std::to_string(skipped) + " not understood";
    if (moved) result += "; " + std::to_string(moved) + " exported against other game figures";
    say(message, size, result);
    return 1;
}
