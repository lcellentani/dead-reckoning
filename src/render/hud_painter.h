#pragma once

#include <SDL3/SDL_gpu.h>

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

#include "scene/scene.h"

namespace dr::render {

// Draws the Hud over a finished picture. Owns Dear ImGui, which nothing outside this class knows about.
//
// ImGui is used for its text and lines only: it has no windows here and gets no mouse or keys.
class HudPainter {
public:
    // The device must outlive this. `format` is that of the textures to draw in.
    HudPainter(SDL_GPUDevice* device, SDL_GPUTextureFormat format);
    ~HudPainter();

    HudPainter(const HudPainter&) = delete;
    HudPainter& operator=(const HudPainter&) = delete;

    // Adds a render pass of its own, because ImGui must copy its triangles to the GPU before a pass begins.
    void draw(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* color, glm::vec2 size, const scene::Hud& hud,
              const glm::mat4& clip_from_world);
};

}  // namespace dr::render
