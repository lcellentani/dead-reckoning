#include "hud_painter.h"

#include <imgui.h>
#include <imgui_impl_sdlgpu3.h>

#include <string>

#include "velocity_marker.h"

namespace dr::render {

namespace {

constexpr ImU32 kWhite = IM_COL32(255, 255, 255, 230);
constexpr ImU32 kGreen = IM_COL32(120, 255, 140, 255);
// Behind everything light, so that it can be read on a light wall too.
constexpr ImU32 kShadow = IM_COL32(0, 0, 0, 170);

ImVec2 to_imgui(glm::vec2 v) {
    return {v.x, v.y};
}

void draw_line(ImDrawList& list, glm::vec2 from, glm::vec2 to) {
    list.AddLine(to_imgui(from), to_imgui(to), kShadow, 4.0f);
    list.AddLine(to_imgui(from), to_imgui(to), kWhite, 2.0f);
}

// Four lines around a gap, so that the point it marks stays visible.
void draw_crosshair(ImDrawList& list, glm::vec2 center) {
    constexpr float kGap = 5.0f;
    constexpr float kEnd = 14.0f;
    for (const glm::vec2 way :
         {glm::vec2{1.0f, 0.0f}, glm::vec2{-1.0f, 0.0f}, glm::vec2{0.0f, 1.0f}, glm::vec2{0.0f, -1.0f}}) {
        draw_line(list, center + kGap * way, center + kEnd * way);
    }
}

// A circle around the point the ship is flying to, or an arrow at the edge if that point is off the screen.
void draw_velocity_marker(ImDrawList& list, const MarkerPlace& marker, float opacity) {
    const ImU32 color = ImGui::GetColorU32(kGreen, opacity);
    const ImU32 shadow = ImGui::GetColorU32(kShadow, opacity);
    if (marker.outwards == glm::vec2{0.0f}) {
        constexpr float kRadius = 9.0f;
        list.AddCircle(to_imgui(marker.point), kRadius, shadow, 0, 4.0f);
        list.AddCircle(to_imgui(marker.point), kRadius, color, 0, 2.0f);
        return;
    }
    const glm::vec2 sideways{-marker.outwards.y, marker.outwards.x};
    const ImVec2 tip = to_imgui(marker.point + 14.0f * marker.outwards);
    const ImVec2 left = to_imgui(marker.point - 8.0f * marker.outwards + 11.0f * sideways);
    const ImVec2 right = to_imgui(marker.point - 8.0f * marker.outwards - 11.0f * sideways);
    list.AddTriangle(tip, left, right, shadow, 5.0f);
    list.AddTriangleFilled(tip, left, right, color);
}

void draw_text(ImDrawList& list, ImVec2 place, const std::string& text) {
    list.AddText({place.x + 1.0f, place.y + 1.0f}, kShadow, text.c_str());
    list.AddText(place, kWhite, text.c_str());
}

}  // namespace

HudPainter::HudPainter(SDL_GPUDevice* device, SDL_GPUTextureFormat format) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    // ImGui would otherwise save window positions to a file in the working directory.
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetStyle().FontSizeBase = 16.0f;
    ImGui_ImplSDLGPU3_InitInfo info;
    info.Device = device;
    info.ColorTargetFormat = format;
    ImGui_ImplSDLGPU3_Init(&info);
}

HudPainter::~HudPainter() {
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
}

void HudPainter::draw(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* color, glm::vec2 size, const scene::Hud& hud,
                      const glm::mat4& clip_from_world) {
    ImGui::GetIO().DisplaySize = to_imgui(size);
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui::NewFrame();
    ImDrawList& list = *ImGui::GetForegroundDrawList();
    if (hud.crosshair) {
        draw_crosshair(list, 0.5f * size);
    }
    if (hud.velocity_marker_opacity > 0.0f && hud.velocity != glm::vec3{0.0f}) {
        draw_velocity_marker(list, place_velocity_marker(hud.velocity, clip_from_world, size),
                             hud.velocity_marker_opacity);
    }
    constexpr float kMargin = 12.0f;
    draw_text(list, {kMargin, kMargin}, hud.text);
    const float message_width = ImGui::CalcTextSize(hud.message.c_str()).x;
    draw_text(list, {0.5f * (size.x - message_width), 0.2f * size.y}, hud.message);
    ImGui::Render();

    ImDrawData* draw_data = ImGui::GetDrawData();
    ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, commands);
    SDL_GPUColorTargetInfo target{};
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_LOAD;
    target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &target, 1, nullptr);
    ImGui_ImplSDLGPU3_RenderDrawData(draw_data, commands, pass);
    SDL_EndGPURenderPass(pass);
}

}  // namespace dr::render
