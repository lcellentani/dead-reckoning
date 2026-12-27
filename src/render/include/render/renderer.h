#pragma once

#include <cstdint>
#include <string>

#include "scene/scene_history.h"
#include "world/level.h"

struct SDL_GPUBuffer;
struct SDL_GPUCommandBuffer;
struct SDL_GPUDevice;
struct SDL_GPUGraphicsPipeline;
struct SDL_GPUTexture;
struct SDL_Window;

namespace dr::render {

class Renderer {
public:
    // Copies the level's geometry to the GPU, once. The window must outlive the renderer.
    Renderer(SDL_Window* window, const world::Level& level);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Waits until the GPU can take another frame. Read the clock and the input devices after this, not before, or they
    // are already out of date by the time the frame is drawn.
    void wait_for_frame();

    // Draws the blend of the last two Scenes in the window. `fraction` is as in scene::blend().
    void draw_frame(const scene::SceneHistory& scenes, float fraction);

    // Draws the same picture into an image of a fixed size and saves it as a PNG.
    void save_screenshot(const scene::SceneHistory& scenes, float fraction, const std::string& path);

private:
    // The two textures a frame is drawn into.
    struct Target {
        SDL_GPUTexture* color = nullptr;
        SDL_GPUTexture* depth = nullptr;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    void create_pipeline();
    void upload_meshes(const world::Level& level);
    void draw_surfaces(SDL_GPUCommandBuffer* commands, const Target& target, const scene::Scene& scene);

    SDL_Window* window_ = nullptr;
    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUGraphicsPipeline* pipeline_ = nullptr;
    // The level's vertices, followed by those of the ship.
    SDL_GPUBuffer* vertices_ = nullptr;
    std::uint32_t level_vertex_count_ = 0;
    std::uint32_t ship_vertex_count_ = 0;
    glm::vec3 light_position_{0.0f};
    // Replaced when the window changes size.
    SDL_GPUTexture* window_depth_ = nullptr;
    std::uint32_t window_depth_width_ = 0;
    std::uint32_t window_depth_height_ = 0;
};

}  // namespace dr::render
