/* Rumble Lab (FORK-129): the panel, drawn with Dear ImGui (Pose Lab's
 * vendored copy) over the game's finished frame. gfx_sdl3.cpp passes it the
 * window's events and calls it once before each swap.
 *
 * It changes Reload Feel's live figures, replays the reload's click, and
 * draws the last click's strip: the mixed sound's peak each millisecond,
 * where the pad code took the click, and the thuds and ticks as sent. It
 * runs on the GL thread (the lab's settings turn the render thread off). */
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "port_rumble_lab.h"

#ifdef _WIN32
#define LAB_GL_CALL __stdcall
#else
#define LAB_GL_CALL
#endif
#define LAB_GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define LAB_GL_DRAW_FRAMEBUFFER 0x8CA9
typedef void (LAB_GL_CALL *LabGetIntegerv)(unsigned int name, int *data);
typedef void (LAB_GL_CALL *LabBindFramebuffer)(unsigned int target, unsigned int framebuffer);

namespace {

const char *const kLabels[PORT_RUMBLE_LAB_FIELDS] = {
    "Pulse 1 start (ms)", "Pulse 1 length (ms)", "Pulse 2 start (ms)", "Pulse 2 length (ms)",
    "Thud low motor", "Thud high motor", "Tick strength", "Tick frequency (Hz)", "Thud", "Tick",
};

const ImU32 kSound = IM_COL32(150, 200, 255, 255);
const ImU32 kThud = IM_COL32(255, 170, 60, 255);
const ImU32 kTick = IM_COL32(120, 230, 120, 255);
const ImU32 kPlanned = IM_COL32(200, 200, 200, 110);
const ImU32 kGrid = IM_COL32(255, 255, 255, 40);
const ImU32 kZero = IM_COL32(255, 255, 255, 200);
const ImU32 kPickup = IM_COL32(255, 90, 200, 230);

bool sActive;
bool sReady;
bool sFailed;
bool sShown = true;
bool sShiftByQueue;
char sStatus[320] = "Replay (R) plays the reload's click. F2 hides the panel.";
LabGetIntegerv sGetIntegerv;
LabBindFramebuffer sBindFramebuffer;

void log_figures(const char *why)
{
    char line[256];
    portRumbleLabFormat(line, sizeof(line));
    std::fprintf(stderr, "ge: rumble-lab: %s %s\n", why, line);
    std::fflush(stderr);
}

void init(SDL_Window *window)
{
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    if (context == nullptr) { sFailed = true; return; }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = "rumble-lab-panel.ini";
    ImGui::StyleColorsDark();
    float scale = 1.0f;
    if (const char *text = SDL_getenv("GE_RUMBLE_LAB_SCALE")) scale = (float)SDL_atof(text);
    if (scale < 0.5f || scale > 4.0f) scale = 1.0f;
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGui::GetStyle().FontScaleMain = scale;
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w = 0.9f;
    int profile = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
    const char *glsl = profile == SDL_GL_CONTEXT_PROFILE_CORE ? "#version 150"
        : profile == SDL_GL_CONTEXT_PROFILE_ES ? "#version 300 es" : "#version 130";
    if (!ImGui_ImplSDL3_InitForOpenGL(window, context) || !ImGui_ImplOpenGL3_Init(glsl)) { sFailed = true; return; }
    sGetIntegerv = (LabGetIntegerv)SDL_GL_GetProcAddress("glGetIntegerv");
    sBindFramebuffer = (LabBindFramebuffer)SDL_GL_GetProcAddress("glBindFramebuffer");
    sReady = true;
}

void replay()
{
    portRumbleLabRequestReplay();
    std::snprintf(sStatus, sizeof(sStatus), "Replay asked: it plays at the next gun tick, in play.");
}

void figure_row(int field)
{
    ImGui::PushID(field);
    int value = (int)portRumbleLabGetLocked(field);
    const int low = (int)portRumbleLabMin(field), high = (int)portRumbleLabMax(field);
    bool changed;
    if (high == 1) {
        bool on = value != 0;
        changed = ImGui::Checkbox(kLabels[field], &on);
        value = on ? 1 : 0;
    } else {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
        changed = ImGui::SliderInt("##slider", &value, low, high, high > 4096 ? "0x%04X" : "%d");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        changed |= ImGui::InputInt("##exact", &value, 0, 0);
        ImGui::SameLine();
        ImGui::TextUnformatted(kLabels[field]);
    }
    if (changed) {
        portRumbleLabSetLocked(field, value);
        log_figures("set");
    }
    ImGui::PopID();
}

void figures()
{
    for (int field = 0; field < PORT_RUMBLE_LAB_FIELDS; field++) {
        if (field == PORT_RUMBLE_LAB_THUD_ON) ImGui::Separator();
        figure_row(field);
        if (field == PORT_RUMBLE_LAB_THUD_ON) ImGui::SameLine();
    }
}

void actions()
{
    if (ImGui::Button("Replay (R)")) replay();
    ImGui::SameLine();
    if (ImGui::Button("Copy")) {
        char line[256];
        portRumbleLabFormat(line, sizeof(line));
        SDL_SetClipboardText(line);
        log_figures("copied");
        std::snprintf(sStatus, sizeof(sStatus), "Copied: %s", line);
    }
    ImGui::SameLine();
    if (ImGui::Button("Shipped figures")) {
        const int32_t *shipped = (const int32_t *)&g_PortReloadFeelShipped;
        for (int field = 0; field < PORT_RUMBLE_LAB_FIELDS; field++) portRumbleLabSetLocked(field, shipped[field]);
        log_figures("shipped");
    }
    ImGui::SameLine();
    ImGui::Checkbox("Sound when heard (queue)", &sShiftByQueue);
    ImGui::TextDisabled("Turn the Music volume down so the strip shows the click alone.");
}

float strip_x(float left, float width, int ms)
{
    return left + width * (float)(ms + PORT_RUMBLE_LAB_STRIP_BEFORE_MS) / (float)PORT_RUMBLE_LAB_STRIP_MS;
}

void planned_pulses(ImDrawList *draw, float left, float width, float top, float rowHeight, int fromMs)
{
    const PortReloadFeelFigures *f = portReloadFeelFigures();
    const int starts[2] = {f->firstMs, f->secondMs}, lengths[2] = {f->firstLen, f->secondLen};
    for (int row = 0; row < 2; row++) {
        const float y = top + rowHeight * (float)row;
        for (int pulse = 0; pulse < 2; pulse++) {
            const int from = fromMs + starts[pulse];
            draw->AddRect(ImVec2(strip_x(left, width, from), y + 2.0f),
                          ImVec2(strip_x(left, width, from + lengths[pulse]), y + rowHeight - 2.0f), kPlanned);
        }
    }
}

void strip()
{
    static PortRumbleLabStrip data;
    const bool have = portRumbleLabStripLocked(&data, sShiftByQueue ? 1 : 0) != 0;
    const float width = ImGui::GetFontSize() * 48.0f;
    const float soundHeight = ImGui::GetFontSize() * 5.0f, rowHeight = ImGui::GetFontSize() * 1.4f;
    const float labelHeight = ImGui::GetFontSize() * 1.3f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float left = origin.x, top = origin.y + labelHeight;
    const float rowsTop = top + soundHeight + 4.0f, bottom = rowsTop + rowHeight * 2.0f;
    ImGui::InvisibleButton("strip", ImVec2(width, bottom - origin.y + 2.0f));
    ImDrawList *draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, top), ImVec2(left + width, bottom), IM_COL32(0, 0, 0, 120));
    for (int ms = -PORT_RUMBLE_LAB_STRIP_BEFORE_MS; ms < PORT_RUMBLE_LAB_STRIP_MS - PORT_RUMBLE_LAB_STRIP_BEFORE_MS; ms += 50) {
        const float x = strip_x(left, width, ms);
        draw->AddLine(ImVec2(x, top), ImVec2(x, bottom), ms == 0 ? kZero : kGrid);
        if (ms % 100 == 0) {
            char label[16];
            std::snprintf(label, sizeof(label), "%d", ms);
            draw->AddText(ImVec2(x + 2.0f, origin.y), kGrid | IM_COL32(0, 0, 0, 255), label);
        }
    }
    draw->AddText(ImVec2(left - ImGui::GetFontSize() * 3.2f, rowsTop), kThud, "thud");
    draw->AddText(ImVec2(left - ImGui::GetFontSize() * 3.2f, rowsTop + rowHeight), kTick, "tick");
    draw->AddText(ImVec2(left - ImGui::GetFontSize() * 3.2f, top), kSound, "sound");
    if (!have) {
        draw->AddText(ImVec2(left + 8.0f, top + 8.0f), kZero, "No click yet: press Replay, or reload a gun.");
        return;
    }
    for (int i = 0; i < PORT_RUMBLE_LAB_STRIP_MS; i++) {
        if (data.peak[i] == 0) continue;
        const float x = left + width * ((float)i + 0.5f) / (float)PORT_RUMBLE_LAB_STRIP_MS;
        const float h = soundHeight * (float)data.peak[i] / 32767.0f;
        draw->AddLine(ImVec2(x, top + soundHeight - h), ImVec2(x, top + soundHeight), kSound);
    }
    const int pickup = data.pickupMs == PORT_RUMBLE_LAB_NO_PICKUP ? 0 : data.pickupMs;
    planned_pulses(draw, left, width, rowsTop, rowHeight, pickup);
    if (data.pickupMs != PORT_RUMBLE_LAB_NO_PICKUP) {
        const float x = strip_x(left, width, data.pickupMs);
        draw->AddLine(ImVec2(x, top), ImVec2(x, bottom), kPickup);
    }
    for (int i = 0; i < data.pulseCount; i++) {
        const PortRumbleLabPulse &p = data.pulses[i];
        const float y = rowsTop + rowHeight * (float)p.row;
        draw->AddRectFilled(ImVec2(strip_x(left, width, p.startMs), y + 3.0f),
                            ImVec2(strip_x(left, width, p.startMs + p.lenMs), y + rowHeight - 3.0f),
                            p.row == 0 ? kThud : kTick);
    }
    if (ImGui::IsItemHovered()) {
        const float at = (ImGui::GetIO().MousePos.x - left) / width * (float)PORT_RUMBLE_LAB_STRIP_MS;
        const int index = at < 0.0f ? 0 : at >= (float)PORT_RUMBLE_LAB_STRIP_MS ? PORT_RUMBLE_LAB_STRIP_MS - 1 : (int)at;
        ImGui::SetTooltip("%d ms after the click\nsound peak %d", index - PORT_RUMBLE_LAB_STRIP_BEFORE_MS, (int)data.peak[index]);
    }
    ImGui::Text("Pink: the pad code took the click at %d ms. Outlines: the figures from there. Filled: as sent.%s",
                data.pickupMs == PORT_RUMBLE_LAB_NO_PICKUP ? 0 : data.pickupMs,
                sShiftByQueue ? "" : " Sound as mixed.");
    if (sShiftByQueue) ImGui::Text("Sound moved %d ms later: the queue when the click was mixed.", (int)data.queueMsAtClick);
}

void panel()
{
    ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.9f);
    ImGui::Begin("Rumble Lab: Reload Feel", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    figures();
    ImGui::Separator();
    actions();
    ImGui::Indent(ImGui::GetFontSize() * 3.5f);
    strip();
    ImGui::Unindent(ImGui::GetFontSize() * 3.5f);
    ImGui::TextWrapped("%s", sStatus);
    ImGui::End();
}

void keys()
{
    if (ImGui::IsKeyPressed(ImGuiKey_F2, false)) sShown = !sShown;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_R, false)) replay();
}

/* GE_RUMBLE_LAB_SELFTEST: one Replay, then the strip's figures in the log
 * and an exit; rumble_lab.py selftest reads the line. */
void selftest()
{
    static int enabled = -1, frames, afterClick;
    if (enabled < 0) { const char *value = SDL_getenv("GE_RUMBLE_LAB_SELFTEST"); enabled = value != nullptr && *value != 0; }
    if (!enabled) return;
    if (++frames == 1) portRumbleLabRequestReplay();
    static PortRumbleLabStrip data;
    const bool have = portRumbleLabStripLocked(&data, 0) != 0;
    if (have) afterClick++;
    if (afterClick < 60 && frames < 60 * 120) return;
    int loudest = -1000, level = 0;
    for (int i = 0; i < PORT_RUMBLE_LAB_STRIP_MS; i++) {
        if (data.peak[i] > level) { level = data.peak[i]; loudest = i - PORT_RUMBLE_LAB_STRIP_BEFORE_MS; }
    }
    const bool pass = have && level > 0 && loudest >= 0 && loudest <= 300;
    std::fprintf(stderr, "ge: rumble-lab: strip sound_peak_ms=%d level=%d pickup_ms=%d pulses=%d\n",
                 loudest, level, have ? (int)data.pickupMs : 0, have ? (int)data.pulseCount : 0);
    std::fprintf(stderr, "ge: rumble-lab: selftest %s\n", pass ? "PASS" : "FAIL");
    std::fflush(stderr);
    std::exit(pass ? 0 : 1);
}

bool is_keyboard(Uint32 type)
{
    return type == SDL_EVENT_KEY_DOWN || type == SDL_EVENT_KEY_UP || type == SDL_EVENT_TEXT_INPUT || type == SDL_EVENT_TEXT_EDITING;
}

bool is_mouse(Uint32 type)
{
    return type == SDL_EVENT_MOUSE_MOTION || type == SDL_EVENT_MOUSE_BUTTON_DOWN || type == SDL_EVENT_MOUSE_BUTTON_UP || type == SDL_EVENT_MOUSE_WHEEL;
}

} // namespace

extern "C" int portRumbleLabUiEvent(const void *sdlEvent)
{
    if (!sReady) return 0;
    const SDL_Event *event = (const SDL_Event *)sdlEvent;
    ImGui_ImplSDL3_ProcessEvent(event); /* hidden too, so F2 brings it back */
    if (!sShown) return 0;
    const ImGuiIO &io = ImGui::GetIO();
    return (is_keyboard(event->type) && io.WantCaptureKeyboard) || (is_mouse(event->type) && io.WantCaptureMouse);
}

extern "C" int portRumbleLabWantsInput(void)
{
    if (!sReady || !sShown) return 0;
    const ImGuiIO &io = ImGui::GetIO();
    return io.WantCaptureKeyboard || io.WantCaptureMouse;
}

extern "C" void portRumbleLabUiFrame(void *sdlWindow)
{
    if (sFailed) return;
    if (!sReady) {
        const char *value = SDL_getenv("GE_RUMBLE_LAB");
        sActive = value != nullptr && *value != 0;
        if (!sActive) { sFailed = true; return; }
        init((SDL_Window *)sdlWindow);
        if (!sReady) { std::fprintf(stderr, "ge: rumble-lab: the panel could not start\n"); return; }
        std::fprintf(stderr, "ge: rumble-lab: panel up\n");
        log_figures("start");
    }
    if (sShown) {
        /* The game grabs the pointer for play; the panel needs it. */
        if (SDL_GetWindowRelativeMouseMode((SDL_Window *)sdlWindow)) SDL_SetWindowRelativeMouseMode((SDL_Window *)sdlWindow, false);
        SDL_ShowCursor();
    }
    int framebuffer = 0;
    if (sGetIntegerv != nullptr) sGetIntegerv(LAB_GL_DRAW_FRAMEBUFFER_BINDING, &framebuffer);
    if (sBindFramebuffer != nullptr && framebuffer != 0) sBindFramebuffer(LAB_GL_DRAW_FRAMEBUFFER, 0);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    keys();
    if (sShown) panel();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (sBindFramebuffer != nullptr && framebuffer != 0) sBindFramebuffer(LAB_GL_DRAW_FRAMEBUFFER, (unsigned int)framebuffer);
    selftest();
}
