#include "hud_painter.h"

#include <imgui.h>
#include <imgui_impl_sdlgpu3.h>

#include "direction_on_screen.h"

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

void draw_velocity_marker(ImDrawList& list, glm::vec2 center) {
    constexpr float kRadius = 9.0f;
    list.AddCircle(to_imgui(center), kRadius, kShadow, 0, 4.0f);
    list.AddCircle(to_imgui(center), kRadius, kGreen, 0, 2.0f);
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
    if (hud.velocity != glm::vec3{0.0f}) {
        if (const auto point = direction_on_screen(hud.velocity, clip_from_world, size)) {
            draw_velocity_marker(list, *point);
        }
    }
    constexpr float kMargin = 12.0f;
    list.AddText({kMargin + 1.0f, kMargin + 1.0f}, kShadow, hud.text.c_str());
    list.AddText({kMargin, kMargin}, kWhite, hud.text.c_str());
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
