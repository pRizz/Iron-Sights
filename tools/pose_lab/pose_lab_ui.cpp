/* Pose Lab (FORK-113): the panel, drawn with Dear ImGui over the game's
 * finished frame. gfx_sdl3.cpp passes it the window's events and calls it
 * once before each swap, after any screenshot, so no picture holds it.
 *
 * It runs on the thread that owns the GL context: the lab's settings turn the
 * render thread off (scripts/port/pose_lab.py). Dear ImGui's GL backend reads
 * the driver's state back each frame to restore it, which the game's own
 * per-frame code never does (AGENTS.md, Render performance); this build is
 * for looking at poses, not for measuring frames. */
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "port_pose_lab.h"

/* The two GL calls the panel makes itself, looked up through SDL so that no
 * GL header is needed beside the backend's. */
#ifdef _WIN32
#define LAB_GL_CALL __stdcall
#else
#define LAB_GL_CALL
#endif
#define LAB_GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define LAB_GL_DRAW_FRAMEBUFFER 0x8CA9
typedef void (LAB_GL_CALL *LabGetIntegerv)(unsigned int name, int *data);
typedef void (LAB_GL_CALL *LabBindFramebuffer)(unsigned int target, unsigned int framebuffer);
typedef void (LAB_GL_CALL *LabReadPixels)(int x, int y, int width, int height, unsigned int format, unsigned int type, void *data);
typedef void (LAB_GL_CALL *LabPixelStorei)(unsigned int name, int value);
#define LAB_GL_RGB 0x1907
#define LAB_GL_UNSIGNED_BYTE 0x1401
#define LAB_GL_PACK_ALIGNMENT 0x0D05

namespace {

const char *const kWardrobes[] = { "Blue", "Boiler suit", "Jungle", "Snow", "Tuxedo", "Connery" };

bool sReady;
bool sFailed;
bool sAutoLoaded;
char sStatus[256] = "Drag a figure to change it. Ctrl+click types a value.";
ImVec2 sAdsButton; /* its centre, for the self-test's click */
const ImVec2 kDragFrom(1000.0f, 450.0f), kDragTo(1150.0f, 400.0f); /* the self-test's drag, on the scene */
LabGetIntegerv sGetIntegerv;
LabBindFramebuffer sBindFramebuffer;

void init(SDL_Window *window)
{
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    if (context == nullptr) { sFailed = true; return; }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = "pose-lab-panel.ini";
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    float scale = 1.0f;
    if (const char *text = SDL_getenv("GE_POSE_LAB_SCALE")) scale = (float)SDL_atof(text);
    if (scale < 0.5f || scale > 4.0f) scale = 1.0f;
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGui::GetStyle().FontScaleMain = scale;
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w = 0.88f;
    int profile = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
    const char *glsl = profile == SDL_GL_CONTEXT_PROFILE_CORE ? "#version 150"
        : profile == SDL_GL_CONTEXT_PROFILE_ES ? "#version 300 es" : "#version 130";
    if (!ImGui_ImplSDL3_InitForOpenGL(window, context) || !ImGui_ImplOpenGL3_Init(glsl)) { sFailed = true; return; }
    sGetIntegerv = (LabGetIntegerv)SDL_GL_GetProcAddress("glGetIntegerv");
    sBindFramebuffer = (LabBindFramebuffer)SDL_GL_GetProcAddress("glBindFramebuffer");
    sReady = true;
}

void help_marker(const char *text)
{
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

/* One figure's row: the control, a reset button when it is changed, and the
 * game's own figure in the tooltip. */
void figure_row(int item, int param)
{
    const PortPoseLabParamInfo &info = *portPoseLabParamInfo(param);
    const float *current = portPoseLabValue(item, param);
    const float *base = portPoseLabBase(item, param);
    const bool changed = portPoseLabChanged(item, param) != 0;
    float values[3] = { current[0], current[1], current[2] };
    bool edited = false;
    ImGui::PushID(param);
    if (changed) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.82f, 0.35f, 1.0f));
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    if (info.flag) {
        bool on = values[0] != 0.0f;
        if (ImGui::Checkbox(info.label, &on)) { values[0] = on ? 1.0f : 0.0f; edited = true; }
    } else if (info.count == 3) {
        edited = ImGui::DragFloat3(info.label, values, info.step, 0.0f, 0.0f, "%.3f");
    } else {
        edited = ImGui::DragFloat(info.label, values, info.step, 0.0f, 0.0f, "%.4f");
    }
    if (changed) ImGui::PopStyleColor();
    if (edited) portPoseLabSet(item, param, values);
    char tip[512];
    if (info.flag) {
        std::snprintf(tip, sizeof(tip), "%s\n\nThe game has: %s\n%s", info.help, base[0] != 0.0f ? "yes" : "no", info.source);
    } else if (info.count == 3) {
        std::snprintf(tip, sizeof(tip), "%s\n\nThe game has: %g, %g, %g\n%s", info.help, base[0], base[1], base[2], info.source);
    } else {
        std::snprintf(tip, sizeof(tip), "%s\n\nThe game has: %g\n%s", info.help, base[0], info.source);
    }
    help_marker(tip);
    if (changed) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset")) portPoseLabReset(item, param);
    }
    ImGui::PopID();
}

void figures(int item)
{
    const char *group = nullptr;
    bool open = false;
    for (int param = 0; param < POSE_LAB_PARAM_COUNT; param++) {
        const PortPoseLabParamInfo &info = *portPoseLabParamInfo(param);
        if (!portPoseLabKnown(item, param)) continue;
        if (group == nullptr || std::strcmp(group, info.group) != 0) {
            group = info.group;
            open = ImGui::CollapsingHeader(group, ImGuiTreeNodeFlags_DefaultOpen);
        }
        if (open) figure_row(item, param);
    }
    if (group == nullptr) ImGui::TextDisabled("Waiting for the stage to load...");
}

void fixture(PortPoseLabView &view)
{
    const PortPoseLabItem *shown = portPoseLabItemById(view.item);
    const bool busy = portPoseLabCaptureBusy() != 0;
    if (ImGui::BeginCombo("Gun", shown != nullptr ? shown->name : "?")) {
        for (int i = 0; i < portPoseLabItemCount(); i++) {
            const PortPoseLabItem &item = *portPoseLabItemAt(i);
            char label[96];
            std::snprintf(label, sizeof(label), "%s%s", item.name, portPoseLabItemChanged(item.id) ? "  *" : "");
            if (ImGui::Selectable(label, item.id == view.item)) view.item = item.id;
        }
        ImGui::EndCombo();
    }
    ImGui::Combo("Wardrobe", &view.wardrobe, kWardrobes, IM_ARRAYSIZE(kWardrobes));
    bool hipArms = view.hipArms != 0, stock = view.stock != 0;
    if (ImGui::Checkbox("Hip-Fire Arms", &hipArms)) view.hipArms = hipArms;
    help_marker("Long guns keep their generated arms at the hip (FORK-075). Off, the arms fade in as the gun rises.");
    ImGui::SameLine();
    if (ImGui::Checkbox("Original models", &stock)) view.stock = stock;
    help_marker("No generated arms and no replaced sleeves: the weapon models as the game shipped them, in the same pose.");
    ImGui::BeginDisabled(busy);
    ImGui::SliderFloat("ADS blend", &view.blend, 0.0f, 1.0f, "%.2f");
    if (ImGui::Button("Hip")) view.blend = 0.0f;
    ImGui::SameLine();
    if (ImGui::Button("Half")) view.blend = 0.5f;
    ImGui::SameLine();
    if (ImGui::Button("ADS")) view.blend = 1.0f;
    sAdsButton = ImVec2((ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) * 0.5f,
                        (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) * 0.5f);
    ImGui::EndDisabled();
    if (shown != nullptr && std::strcmp(shown->enumName, "ITEM_SNIPERRIFLE") == 0 && view.blend >= 1.0f) {
        ImGui::TextDisabled("The sniper's scope hides the gun and hands at a settled ADS.");
    }
}

/* Turning the orbit camera on by a drag or a side button also steps it back,
 * once: the gun's origin is a forearm's length from the eye, too near to see
 * the gun whole from its side. The checkbox alone keeps the player's eye. */
void orbit_begin(PortPoseLabView &view)
{
    if (view.orbit) return;
    view.orbit = 1;
    if (view.distance == 0.0f) view.distance = 60.0f;
}

/* The orbit camera's own rows. Dragging the scene sets the same figures. */
void camera(PortPoseLabView &view)
{
    const float quarter = 1.5707963f;
    bool orbit = view.orbit != 0;
    if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (ImGui::Checkbox("Orbit camera", &orbit)) view.orbit = orbit;
    help_marker("Turns the gun, hands and arms about the gun, and depth tests every surface, so what hides what is "
                "the geometry's doing. Off, the view is the player's and the game draws in its own order.\n\n"
                "On the scene: drag with the left button to turn, with the right or middle button to move, and "
                "roll the wheel to step back. The stock models have only the faces the player sees, and their "
                "lighting stays the player's.");
    ImGui::SameLine();
    if (ImGui::Button("Player's view")) portPoseLabOrbitReset();
    const struct { const char *label; float yaw, pitch; } sides[] = {
        { "Left", quarter, 0.0f }, { "Right", -quarter, 0.0f }, { "Top", 0.0f, quarter },
        { "Below", 0.0f, -quarter }, { "Front", 2.0f * quarter, 0.0f },
    };
    for (const auto &side : sides) {
        if (ImGui::Button(side.label)) { orbit_begin(view); view.yaw = side.yaw; view.pitch = side.pitch; }
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::BeginDisabled(!orbit);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    ImGui::SliderAngle("Turn", &view.yaw, -180.0f, 180.0f);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    ImGui::SliderAngle("Tilt", &view.pitch, -90.0f, 90.0f);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    ImGui::DragFloat("Step back", &view.distance, 0.25f, -30.0f, 300.0f, "%.1f");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    ImGui::DragFloat2("Move", &view.panX, 0.1f, -100.0f, 100.0f, "%.1f");
    ImGui::EndDisabled();
}

/* The handle picker: which three-part figure the scene's arrows move. */
void handle_rows(const PortPoseLabView &view)
{
    if (!ImGui::CollapsingHeader("Handles", ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (ImGui::RadioButton("None", portPoseLabHandle() < 0)) portPoseLabHandleSet(-1);
    help_marker("Pick a figure, then drag one of its three arrows on the scene: red is the figure's x, green its y "
                "and blue its z, each drawn the way that part moves the hand or elbow in this view. An arrow that "
                "points at the camera is faint: turn the orbit camera to reach it. The dots are the palms and "
                "elbows of the generated arms.");
    int shown = 0;
    for (int i = 0; i < POSE_LAB_HANDLES; i++) {
        const int param = portPoseLabHandleParam(i);
        if (!portPoseLabKnown(view.item, param)) continue;
        if (shown++ % 2 == 1) ImGui::SameLine(ImGui::GetFontSize() * 14.0f);
        if (ImGui::RadioButton(portPoseLabParamInfo(param)->label, portPoseLabHandle() == param)) portPoseLabHandleSet(param);
    }
    if (shown == 0) ImGui::TextDisabled("This gun has no generated arms: its hands are the weapon model's.");
}

struct LabArrow { ImVec2 from, to, unit; bool usable; }; /* unit: pixels one unit of the figure moves the handle */
struct { int axis = -1; ImVec2 mouse, unit; float values[3]; int param, item; } sDrag;
LabArrow sArrows[3];
bool sArrowsShown;

float segment_distance(ImVec2 point, ImVec2 a, ImVec2 b)
{
    const float dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
    float t = length > 0.0f ? ((point.x - a.x) * dx + (point.y - a.y) * dy) / length : 0.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return std::sqrt((point.x - a.x - t * dx) * (point.x - a.x - t * dx) + (point.y - a.y - t * dy) * (point.y - a.y - t * dy));
}

/* The chosen handle's arrows and the anchors' dots, drawn over the scene, and
 * the drag of an arrow. Returns whether the pointer is the handle's, in which
 * case the orbit camera leaves it alone. */
bool scene_handles(const PortPoseLabView &view)
{
    const ImGuiIO &io = ImGui::GetIO();
    const ImU32 colours[3] = { IM_COL32(235, 80, 70, 255), IM_COL32(90, 200, 90, 255), IM_COL32(80, 140, 255, 255) };
    const char *const names[3] = { "x", "y", "z" };
    const float reach = 90.0f, grab = 9.0f;
    ImDrawList *draw = ImGui::GetBackgroundDrawList();
    float origin[2], axes[3][2], spot[2];
    sArrowsShown = false;
    if (sDrag.axis >= 0 && (!io.MouseDown[0] || sDrag.item != view.item || sDrag.param != portPoseLabHandle())) sDrag.axis = -1;
    for (int hand = 0; hand < 2; hand++) {
        for (int elbow = 0; elbow < 2; elbow++) {
            if (!portPoseLabAnchor(hand, elbow, spot)) continue;
            draw->AddCircleFilled(ImVec2(spot[0] * io.DisplaySize.x, spot[1] * io.DisplaySize.y), 3.5f, IM_COL32(255, 255, 255, 200));
            draw->AddCircle(ImVec2(spot[0] * io.DisplaySize.x, spot[1] * io.DisplaySize.y), 3.5f, IM_COL32(0, 0, 0, 220));
        }
    }
    if (!portPoseLabHandleGizmo(origin, axes)) { sDrag.axis = -1; return false; }
    const ImVec2 from(origin[0] * io.DisplaySize.x, origin[1] * io.DisplaySize.y);
    int hovered = -1;
    float nearest = grab;
    for (int axis = 0; axis < 3; axis++) {
        LabArrow &arrow = sArrows[axis];
        arrow.unit = ImVec2(axes[axis][0] * io.DisplaySize.x, axes[axis][1] * io.DisplaySize.y);
        const float length = std::sqrt(arrow.unit.x * arrow.unit.x + arrow.unit.y * arrow.unit.y);
        arrow.usable = length > 0.75f; /* under a pixel a unit: it points at the camera */
        arrow.from = from;
        arrow.to = arrow.usable ? ImVec2(from.x + arrow.unit.x / length * reach, from.y + arrow.unit.y / length * reach) : from;
        const float distance = segment_distance(io.MousePos, arrow.from, arrow.to);
        if (arrow.usable && !io.WantCaptureMouse && distance < nearest) { nearest = distance; hovered = axis; }
    }
    sArrowsShown = true;
    if (sDrag.axis < 0 && hovered >= 0 && io.MouseClicked[0]) {
        const float *now = portPoseLabValue(view.item, portPoseLabHandle());
        sDrag.axis = hovered;
        sDrag.mouse = io.MousePos;
        sDrag.unit = sArrows[hovered].unit;
        sDrag.param = portPoseLabHandle();
        sDrag.item = view.item;
        std::memcpy(sDrag.values, now, sizeof(sDrag.values));
    }
    if (sDrag.axis >= 0) {
        /* The pointer's travel along the arrow as it was when the drag began, in the figure's units. */
        const float along = ((io.MousePos.x - sDrag.mouse.x) * sDrag.unit.x + (io.MousePos.y - sDrag.mouse.y) * sDrag.unit.y)
            / (sDrag.unit.x * sDrag.unit.x + sDrag.unit.y * sDrag.unit.y);
        float values[3] = { sDrag.values[0], sDrag.values[1], sDrag.values[2] };
        values[sDrag.axis] = std::round((values[sDrag.axis] + along) * 1000.0f) / 1000.0f; /* thousandths: an export reads cleanly */
        portPoseLabSet(view.item, sDrag.param, values);
    }
    for (int axis = 0; axis < 3; axis++) {
        const LabArrow &arrow = sArrows[axis];
        const bool lit = axis == sDrag.axis || (sDrag.axis < 0 && axis == hovered);
        if (!arrow.usable) { draw->AddCircle(from, 7.0f + 3.0f * (float)axis, (colours[axis] & 0x00FFFFFFu) | 0x70000000u); continue; }
        const float dx = (arrow.to.x - from.x) / reach, dy = (arrow.to.y - from.y) / reach;
        draw->AddLine(from, arrow.to, IM_COL32(0, 0, 0, 200), lit ? 7.0f : 5.0f);
        draw->AddLine(from, arrow.to, colours[axis], lit ? 4.5f : 2.5f);
        draw->AddTriangleFilled(ImVec2(arrow.to.x + dx * 12.0f, arrow.to.y + dy * 12.0f),
                                ImVec2(arrow.to.x - dy * 6.0f, arrow.to.y + dx * 6.0f),
                                ImVec2(arrow.to.x + dy * 6.0f, arrow.to.y - dx * 6.0f), colours[axis]);
        draw->AddText(ImVec2(arrow.to.x + dx * 18.0f - 3.0f, arrow.to.y + dy * 18.0f - 7.0f), colours[axis], names[axis]);
    }
    draw->AddCircleFilled(from, 5.0f, IM_COL32(255, 220, 90, 255));
    draw->AddCircle(from, 5.0f, IM_COL32(0, 0, 0, 255));
    return sDrag.axis >= 0 || hovered >= 0;
}

/* The orbit camera's mouse, on the scene: wherever the panel does not want
 * the pointer. A drag that starts on the panel stays the panel's. */
void scene_mouse(PortPoseLabView &view)
{
    const ImGuiIO &io = ImGui::GetIO();
    const float pi = 3.14159265f, turn = 0.008f, move = 0.04f;
    const bool moved = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f;
    if (io.WantCaptureMouse) return;
    if (io.MouseDown[0] && moved) {
        orbit_begin(view);
        view.yaw += io.MouseDelta.x * turn;
        view.pitch += io.MouseDelta.y * turn;
        if (view.yaw > pi) view.yaw -= 2.0f * pi;
        if (view.yaw < -pi) view.yaw += 2.0f * pi;
        if (view.pitch > pi * 0.5f) view.pitch = pi * 0.5f;
        if (view.pitch < -pi * 0.5f) view.pitch = -pi * 0.5f;
    } else if ((io.MouseDown[1] || io.MouseDown[2]) && moved) {
        orbit_begin(view);
        view.panX += io.MouseDelta.x * move;
        view.panY -= io.MouseDelta.y * move;
    }
    if (io.MouseWheel != 0.0f) {
        orbit_begin(view);
        view.distance -= io.MouseWheel * 3.0f;
        if (view.distance < -30.0f) view.distance = -30.0f;
        if (view.distance > 300.0f) view.distance = 300.0f;
    }
}

void actions(const PortPoseLabView &view)
{
    const bool busy = portPoseLabCaptureBusy() != 0;
    const char *path = portPoseLabFilePath();
    if (ImGui::Button("Export")) portPoseLabExport(path, sStatus, sizeof(sStatus));
    help_marker("Writes every gun with a changed figure to the export file, with old and new figures and table rows as C.");
    ImGui::SameLine();
    if (ImGui::Button("Load")) portPoseLabLoad(path, sStatus, sizeof(sStatus));
    help_marker("Sets the changed figures from the export file. Other figures are left alone.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!portPoseLabItemChanged(view.item));
    if (ImGui::Button("Reset gun")) portPoseLabResetItem(view.item);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!portPoseLabAnyChanged());
    if (ImGui::Button("Reset all")) portPoseLabResetAll();
    ImGui::EndDisabled();
    ImGui::BeginDisabled(busy);
    if (ImGui::Button("Picture")) {
        portPoseLabShotRequest();
        std::snprintf(sStatus, sizeof(sStatus), "Picture taken into the lab's folder (pose_*.bmp).");
    }
    help_marker("Saves this view without the panel.");
    ImGui::SameLine();
    if (ImGui::Button("Pictures of the raise")) {
        portPoseLabCaptureRaise();
        std::snprintf(sStatus, sizeof(sStatus), "Five pictures: blends 0, 0.25, 0.5, 0.75 and 1.");
    }
    ImGui::EndDisabled();
    ImGui::TextWrapped("%s", sStatus);
    ImGui::TextDisabled("File: %s", path);
}

void panel()
{
    PortPoseLabView &view = *portPoseLabView();
    /* A sidebar down the window's left edge, as wide as the strip the picture
     * leaves there (portPoseLabSceneShift): at 1600x900 it covers none of the
     * review frame. The strip is worked out as if no picture were being
     * taken, so the sidebar keeps its width through one. */
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    const float font = ImGui::GetFontSize(), strip = size.x - std::floor(size.y * 4.0f / 3.0f);
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(strip < font * 30.0f ? font * 30.0f : strip > font * 40.0f ? font * 40.0f : strip, size.y));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    const bool open = ImGui::Begin("Pose Lab", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);
    ImGui::PopStyleVar();
    if (open) {
        fixture(view);
        camera(view);
        handle_rows(view);
        ImGui::Separator();
        actions(view);
        ImGui::Separator();
        figures(view.item);
    }
    ImGui::End();
    if (!scene_handles(view)) scene_mouse(view);
}

/* The window with the panel on it, as a bottom-up 24-bit BMP. */
bool window_picture(SDL_Window *window, const char *name)
{
    const LabReadPixels read = (LabReadPixels)SDL_GL_GetProcAddress("glReadPixels");
    const LabPixelStorei store = (LabPixelStorei)SDL_GL_GetProcAddress("glPixelStorei");
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    if (read == nullptr || store == nullptr || width <= 0 || height <= 0) return false;
    const unsigned int stride = ((unsigned int)width * 3u + 3u) & ~3u;
    unsigned char *pixels = (unsigned char *)SDL_calloc(stride, (size_t)height);
    if (pixels == nullptr) return false;
    store(LAB_GL_PACK_ALIGNMENT, 4);
    read(0, 0, width, height, LAB_GL_RGB, LAB_GL_UNSIGNED_BYTE, pixels);
    for (int y = 0; y < height; y++) { /* RGB to BGR */
        unsigned char *row = pixels + (size_t)y * stride;
        for (int x = 0; x < width; x++) {
            const unsigned char red = row[x * 3];
            row[x * 3] = row[x * 3 + 2];
            row[x * 3 + 2] = red;
        }
    }
    unsigned char header[54] = { 'B', 'M' };
    const unsigned int size = stride * (unsigned int)height, total = 54 + size, offset = 54, info = 40;
    const unsigned short planes = 1, bits = 24;
    std::memcpy(header + 2, &total, 4);
    std::memcpy(header + 10, &offset, 4);
    std::memcpy(header + 14, &info, 4);
    std::memcpy(header + 18, &width, 4);
    std::memcpy(header + 22, &height, 4);
    std::memcpy(header + 26, &planes, 2);
    std::memcpy(header + 28, &bits, 2);
    std::memcpy(header + 34, &size, 4);
    FILE *file = std::fopen(name, "wb");
    const bool written = file != nullptr && std::fwrite(header, 1, 54, file) == 54 && std::fwrite(pixels, 1, size, file) == size;
    if (file != nullptr) std::fclose(file);
    SDL_free(pixels);
    return written;
}

/* A mouse event for the self-test, sent through SDL's queue so that it
 * reaches the panel the way the owner's mouse does: the game's event loop. */
void push_mouse(SDL_Window *window, Uint32 type, ImVec2 at)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        event.motion.windowID = SDL_GetWindowID(window);
        event.motion.x = (float)(int)at.x; /* SDL3's are floats; whole pixels as before */
        event.motion.y = (float)(int)at.y;
    } else {
        event.button.windowID = SDL_GetWindowID(window);
        event.button.button = SDL_BUTTON_LEFT;
        event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.clicks = 1;
        event.button.x = (float)(int)at.x;
        event.button.y = (float)(int)at.y;
    }
    SDL_PushEvent(&event);
}

/* GE_POSE_LAB_SELFTEST (scripts/port/pose_lab.py selftest): the lab's own
 * check, a frame at a time once the fixture knows the game's figures. It
 * changes one figure of the KF7, clicks the panel's ADS button, takes
 * pictures before and after the change and at the settled ADS, drags the
 * scene to turn the orbit camera and takes a fourth, picks the trigger grip's
 * handle and drags its longest arrow, exports, resets, loads the export back
 * and compares, then leaves with status 0 on PASS and 1 on FAIL. */
void selftest(SDL_Window *window)
{
    static int enabled = -1, frame, axis = -1;
    static float changed[3], grip[3], pull;
    static ImVec2 hold, let_go;
    const float travel = 60.0f; /* pixels the handle's arrow is dragged */
    if (enabled < 0) { const char *value = SDL_getenv("GE_POSE_LAB_SELFTEST"); enabled = value != nullptr && *value != 0; }
    PortPoseLabView &view = *portPoseLabView();
    if (!enabled || !portPoseLabKnown(view.item, POSE_LAB_HIP_SUPPORT)) return;
    const int item = view.item;
    char message[256];
    switch (++frame) {
    case 40: portPoseLabShotRequest(); break; /* the game's own hip fit */
    case 50: {
        const float *base = portPoseLabBase(item, POSE_LAB_HIP_SUPPORT);
        changed[0] = base[0] + 3.0f; changed[1] = base[1] - 4.0f; changed[2] = base[2] - 8.0f;
        portPoseLabSet(item, POSE_LAB_HIP_SUPPORT, changed);
        break;
    }
    case 90: portPoseLabShotRequest(); break; /* the changed fit */
    case 100: push_mouse(window, SDL_EVENT_MOUSE_MOTION, sAdsButton); break; /* a click on the ADS button */
    case 104: push_mouse(window, SDL_EVENT_MOUSE_BUTTON_DOWN, sAdsButton); break;
    case 108: push_mouse(window, SDL_EVENT_MOUSE_BUTTON_UP, sAdsButton); break;
    case 140: portPoseLabShotRequest(); break; /* a settled ADS */
    case 150: push_mouse(window, SDL_EVENT_MOUSE_MOTION, kDragFrom); break; /* a drag on the scene */
    case 154: push_mouse(window, SDL_EVENT_MOUSE_BUTTON_DOWN, kDragFrom); break;
    case 158: push_mouse(window, SDL_EVENT_MOUSE_MOTION, kDragTo); break;
    case 162: push_mouse(window, SDL_EVENT_MOUSE_BUTTON_UP, kDragTo); break;
    case 200: portPoseLabShotRequest(); break; /* the same pose from the orbit camera */
    case 204: portPoseLabHandleSet(POSE_LAB_GRIP_TRIGGER); break;
    case 212: { /* take hold of the middle of the handle's longest arrow */
        float longest = 0.0f;
        for (int i = 0; sArrowsShown && i < 3; i++) {
            const float length = sArrows[i].unit.x * sArrows[i].unit.x + sArrows[i].unit.y * sArrows[i].unit.y;
            if (sArrows[i].usable && length > longest) { longest = length; axis = i; }
        }
        if (axis < 0) break;
        const LabArrow &arrow = sArrows[axis];
        const float length = std::sqrt(longest);
        std::memcpy(grip, portPoseLabValue(item, POSE_LAB_GRIP_TRIGGER), sizeof(grip));
        hold = ImVec2((arrow.from.x + arrow.to.x) * 0.5f, (arrow.from.y + arrow.to.y) * 0.5f);
        let_go = ImVec2(hold.x + arrow.unit.x / length * travel, hold.y + arrow.unit.y / length * travel);
        pull = travel / length; /* the figure's units that many pixels are worth */
        push_mouse(window, SDL_EVENT_MOUSE_MOTION, hold);
        break;
    }
    case 216: if (axis >= 0) push_mouse(window, SDL_EVENT_MOUSE_BUTTON_DOWN, hold); break;
    case 220: if (axis >= 0) push_mouse(window, SDL_EVENT_MOUSE_MOTION, let_go); break;
    case 224: if (axis >= 0) push_mouse(window, SDL_EVENT_MOUSE_BUTTON_UP, let_go); break;
    case 240: {
        const bool panel = window_picture(window, "pose-lab-panel.bmp");
        const bool exported = portPoseLabExport(portPoseLabFilePath(), message, sizeof(message)) != 0;
        portPoseLabResetAll();
        const bool cleared = !portPoseLabAnyChanged();
        const bool loaded = portPoseLabLoad(portPoseLabFilePath(), message, sizeof(message)) != 0;
        const bool same = portPoseLabChanged(item, POSE_LAB_HIP_SUPPORT)
            && std::memcmp(portPoseLabValue(item, POSE_LAB_HIP_SUPPORT), changed, sizeof(changed)) == 0;
        const bool pictures = portPoseLabShotCount(item) == 4;
        const bool clicked = view.blend == 1.0f;
        /* 150 pixels right and 50 up, at 0.008 radians a pixel. */
        const bool orbited = view.orbit && view.distance == 60.0f && view.yaw > 1.1f && view.yaw < 1.3f && view.pitch < -0.3f && view.pitch > -0.5f;
        /* The dragged part moved by what the pixels were worth, and only that part. */
        const float *now = portPoseLabValue(item, POSE_LAB_GRIP_TRIGGER);
        bool handled = axis >= 0 && pull > 0.0f;
        for (int i = 0; handled && i < 3; i++) {
            const float moved = now[i] - grip[i];
            handled = i == axis ? moved > pull * 0.9f && moved < pull * 1.1f : moved == 0.0f;
        }
        const bool pass = panel && clicked && orbited && handled && exported && cleared && loaded && same && pictures;
        std::fprintf(stderr, "ge: pose-lab: selftest %s (panel=%d click=%d orbit=%d handle=%d export=%d reset=%d load=%d same=%d pictures=%d) %s\n",
                     pass ? "PASS" : "FAIL", panel, clicked, orbited, handled, exported, cleared, loaded, same, pictures, message);
        if (axis >= 0) std::fprintf(stderr, "ge: pose-lab: selftest handle: part %d by %.3f for %.0f pixels (%.3f expected)\n",
                                    axis, now[axis] - grip[axis], travel, pull);
        std::fflush(stderr);
        std::exit(pass ? 0 : 1);
    }
    default: break;
    }
}

} // namespace

extern "C" void portPoseLabUiEvent(const void *sdlEvent)
{
    if (sReady) ImGui_ImplSDL3_ProcessEvent((const SDL_Event *)sdlEvent);
}

extern "C" void portPoseLabUiFrame(void *sdlWindow)
{
    if (!portPoseLabActive() || sFailed) return;
    if (!sReady) {
        init((SDL_Window *)sdlWindow);
        if (!sReady) { std::fprintf(stderr, "ge: pose-lab: the panel could not start\n"); return; }
        std::fprintf(stderr, "ge: pose-lab: panel up\n");
    }
    /* The game hides and grabs the pointer for play; the panel needs it. */
    if (SDL_GetWindowRelativeMouseMode((SDL_Window *)sdlWindow)) SDL_SetWindowRelativeMouseMode((SDL_Window *)sdlWindow, false);
    SDL_ShowCursor();
    /* Once the fixture knows the game's figures, take up an earlier export. */
    if (!sAutoLoaded && portPoseLabKnown(portPoseLabView()->item, POSE_LAB_SIGHT_HEIGHT)) {
        sAutoLoaded = true;
        if (FILE *file = std::fopen(portPoseLabFilePath(), "rb")) {
            std::fclose(file);
            portPoseLabLoad(portPoseLabFilePath(), sStatus, sizeof(sStatus));
            std::fprintf(stderr, "ge: pose-lab: %s\n", sStatus);
        }
    }
    /* Draw on the window itself, whatever the game left bound. */
    int framebuffer = 0;
    if (sGetIntegerv != nullptr) sGetIntegerv(LAB_GL_DRAW_FRAMEBUFFER_BINDING, &framebuffer);
    if (sBindFramebuffer != nullptr && framebuffer != 0) sBindFramebuffer(LAB_GL_DRAW_FRAMEBUFFER, 0);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    panel();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    selftest((SDL_Window *)sdlWindow);
    if (sBindFramebuffer != nullptr && framebuffer != 0) sBindFramebuffer(LAB_GL_DRAW_FRAMEBUFFER, (unsigned int)framebuffer);
}
