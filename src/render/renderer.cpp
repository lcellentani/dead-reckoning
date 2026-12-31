#include "render/renderer.h"

#include <SDL3/SDL.h>

#include <cstddef>
#include <cstring>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>
#include <iterator>
#include <span>
#include <stdexcept>
#include <vector>

#include "cell_view.h"
#include "hud_painter.h"
#include "shaders/surface_pixel_shader.h"
#include "shaders/surface_vertex_shader.h"
#include "ship_mesh.h"
#include "surface_mesh.h"

namespace dr::render {

namespace {

constexpr float kVerticalFieldOfView = glm::radians(60.0f);
// Metres. Walls stay at least a ship's radius of 1.5 m from the camera, and even in the corners of a very wide screen
// this stays clear of them. Much closer, and rounding on the GPU now and then leaves a pixel of a wall undrawn.
constexpr float kNearPlane = 0.4f;
constexpr float kFarPlane = 500.0f;  // metres
constexpr SDL_GPUTextureFormat kDepthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
// Magenta, so that a hole in the level cannot be mistaken for a dark wall.
constexpr SDL_FColor kClearColor{1.0f, 0.0f, 1.0f, 1.0f};
constexpr float kClearDepth = 1.0f;
constexpr std::uint32_t kScreenshotWidth = 1280;
constexpr std::uint32_t kScreenshotHeight = 720;

// These two match the cbuffers in shaders/surface.hlsl.
struct VertexUniforms {
    glm::mat4 clip_from_world;
    glm::mat4 world_from_model;
};

struct PixelUniforms {
    glm::vec3 light_position;
    // A cbuffer is a whole number of 16-byte rows.
    float padding = 0.0f;
};

[[noreturn]] void throw_sdl_error(const char* what) {
    throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}

// SDL reports failure as a null pointer or false.
template <typename T>
T check(T result, const char* what) {
    if (!result) {
        throw_sdl_error(what);
    }
    return result;
}

glm::mat4 world_from_pose(const scene::Pose& pose) {
    return glm::translate(glm::mat4(1.0f), pose.position) * glm::mat4_cast(pose.orientation);
}

SDL_GPUShader* create_shader(SDL_GPUDevice* device, std::span<const unsigned char> code, const char* entry_point,
                             SDL_GPUShaderStage stage) {
    const SDL_GPUShaderCreateInfo info{
        .code_size = code.size(),
        .code = code.data(),
        .entrypoint = entry_point,
        .format = SDL_GPU_SHADERFORMAT_DXIL,
        .stage = stage,
        .num_samplers = 0,
        .num_storage_textures = 0,
        .num_storage_buffers = 0,
        .num_uniform_buffers = 1,
        .props = 0,
    };
    return check(SDL_CreateGPUShader(device, &info), "SDL_CreateGPUShader");
}

SDL_GPUTexture* create_target_texture(SDL_GPUDevice* device, SDL_GPUTextureFormat format,
                                      SDL_GPUTextureUsageFlags usage, std::uint32_t width, std::uint32_t height) {
    // Direct3D clears faster, and does not warn, when it knows the clear value from the start.
    const SDL_PropertiesID clear_values = check(SDL_CreateProperties(), "SDL_CreateProperties");
    SDL_SetFloatProperty(clear_values, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_R_FLOAT, kClearColor.r);
    SDL_SetFloatProperty(clear_values, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_G_FLOAT, kClearColor.g);
    SDL_SetFloatProperty(clear_values, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_B_FLOAT, kClearColor.b);
    SDL_SetFloatProperty(clear_values, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_A_FLOAT, kClearColor.a);
    SDL_SetFloatProperty(clear_values, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_DEPTH_FLOAT, kClearDepth);

    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.props = clear_values;
    SDL_GPUTexture* texture = SDL_CreateGPUTexture(device, &info);
    SDL_DestroyProperties(clear_values);
    return check(texture, "SDL_CreateGPUTexture");
}

}  // namespace

Renderer::Renderer(SDL_Window* window, const world::Level& level) : window_(window) {
#ifdef NDEBUG
    constexpr bool kValidate = false;
#else
    constexpr bool kValidate = true;
#endif
    device_ = check(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL, kValidate, "direct3d12"), "SDL_CreateGPUDevice");
    // Waits for the display's refresh by default, so a frame never appears half-drawn.
    check(SDL_ClaimWindowForGPUDevice(device_, window_), "SDL_ClaimWindowForGPUDevice");
    create_pipeline();
    upload_meshes(level);
    hud_painter_ = std::make_unique<HudPainter>(device_, SDL_GetGPUSwapchainTextureFormat(device_, window_));
}

Renderer::~Renderer() {
    SDL_WaitForGPUIdle(device_);
    // Before the device it uses.
    hud_painter_.reset();
    SDL_ReleaseGPUTexture(device_, window_depth_);
    SDL_ReleaseGPUBuffer(device_, vertices_);
    SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
    SDL_ReleaseWindowFromGPUDevice(device_, window_);
    SDL_DestroyGPUDevice(device_);
}

void Renderer::create_pipeline() {
    SDL_GPUShader* vertex_shader =
        create_shader(device_, surface_vertex_shader, "vertex_main", SDL_GPU_SHADERSTAGE_VERTEX);
    SDL_GPUShader* pixel_shader =
        create_shader(device_, surface_pixel_shader, "pixel_main", SDL_GPU_SHADERSTAGE_FRAGMENT);

    const SDL_GPUVertexBufferDescription vertex_buffer{
        .slot = 0,
        .pitch = sizeof(SurfaceVertex),
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
        .instance_step_rate = 0,
    };
    const SDL_GPUVertexAttribute attributes[] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(SurfaceVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(SurfaceVertex, normal)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(SurfaceVertex, color)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(SurfaceVertex, grid)},
    };
    SDL_GPUColorTargetDescription color_target{};
    color_target.format = SDL_GetGPUSwapchainTextureFormat(device_, window_);

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vertex_shader;
    info.fragment_shader = pixel_shader;
    info.vertex_input_state.vertex_buffer_descriptions = &vertex_buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = static_cast<Uint32>(std::size(attributes));
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    // Walls can only be seen from inside the room. A wall built the wrong way round is missing, which is easy to spot.
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    info.rasterizer_state.enable_depth_clip = true;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    info.target_info.color_target_descriptions = &color_target;
    info.target_info.num_color_targets = 1;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = kDepthFormat;
    pipeline_ = check(SDL_CreateGPUGraphicsPipeline(device_, &info), "SDL_CreateGPUGraphicsPipeline");

    SDL_ReleaseGPUShader(device_, vertex_shader);
    SDL_ReleaseGPUShader(device_, pixel_shader);
}

void Renderer::upload_meshes(const world::Level& level) {
    std::vector<SurfaceVertex> vertices = make_level_mesh(level);
    level_vertex_count_ = static_cast<std::uint32_t>(vertices.size());
    const std::vector<SurfaceVertex> cell_view = make_cell_view_mesh(level);
    cell_view_vertex_count_ = static_cast<std::uint32_t>(cell_view.size());
    vertices.insert(vertices.end(), cell_view.begin(), cell_view.end());
    const std::vector<SurfaceVertex> ship = make_ship_mesh();
    ship_vertex_count_ = static_cast<std::uint32_t>(ship.size());
    vertices.insert(vertices.end(), ship.begin(), ship.end());

    const auto byte_count = static_cast<Uint32>(vertices.size() * sizeof(SurfaceVertex));
    const SDL_GPUBufferCreateInfo buffer_info{.usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = byte_count, .props = 0};
    vertices_ = check(SDL_CreateGPUBuffer(device_, &buffer_info), "SDL_CreateGPUBuffer");

    // The CPU cannot write to the buffer the GPU draws from, so the data goes through one that both can reach.
    const SDL_GPUTransferBufferCreateInfo transfer_info{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = byte_count, .props = 0};
    SDL_GPUTransferBuffer* transfer =
        check(SDL_CreateGPUTransferBuffer(device_, &transfer_info), "SDL_CreateGPUTransferBuffer");
    std::memcpy(check(SDL_MapGPUTransferBuffer(device_, transfer, false), "SDL_MapGPUTransferBuffer"), vertices.data(),
                byte_count);
    SDL_UnmapGPUTransferBuffer(device_, transfer);

    SDL_GPUCommandBuffer* commands = check(SDL_AcquireGPUCommandBuffer(device_), "SDL_AcquireGPUCommandBuffer");
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTransferBufferLocation source{.transfer_buffer = transfer, .offset = 0};
    const SDL_GPUBufferRegion destination{.buffer = vertices_, .offset = 0, .size = byte_count};
    SDL_UploadToGPUBuffer(copy, &source, &destination, false);
    SDL_EndGPUCopyPass(copy);
    check(SDL_SubmitGPUCommandBuffer(commands), "SDL_SubmitGPUCommandBuffer");
    SDL_ReleaseGPUTransferBuffer(device_, transfer);
}

void Renderer::draw_scene(SDL_GPUCommandBuffer* commands, const Target& target, const scene::Scene& scene) {
    const glm::vec2 size{static_cast<float>(target.width), static_cast<float>(target.height)};
    const glm::mat4 clip_from_world = glm::perspective(kVerticalFieldOfView, size.x / size.y, kNearPlane, kFarPlane) *
                                      glm::inverse(world_from_pose(scene.camera));
    draw_surfaces(commands, target, scene, clip_from_world);
    hud_painter_->draw(commands, target.color, size, scene.hud, clip_from_world);
}

void Renderer::draw_surfaces(SDL_GPUCommandBuffer* commands, const Target& target, const scene::Scene& scene,
                             const glm::mat4& clip_from_world) {
    SDL_GPUColorTargetInfo color{};
    color.texture = target.color;
    color.clear_color = kClearColor;
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = target.depth;
    depth.clear_depth = kClearDepth;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &color, 1, &depth);
    SDL_BindGPUGraphicsPipeline(pass, pipeline_);
    const SDL_GPUBufferBinding binding{.buffer = vertices_, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);

    // The ship carries the only light, so there is always enough to see by, wherever it flies.
    const PixelUniforms pixel_uniforms{.light_position = scene.camera.position};
    SDL_PushGPUFragmentUniformData(commands, 0, &pixel_uniforms, sizeof(pixel_uniforms));

    VertexUniforms vertex_uniforms{.clip_from_world = clip_from_world, .world_from_model = glm::mat4(1.0f)};
    SDL_PushGPUVertexUniformData(commands, 0, &vertex_uniforms, sizeof(vertex_uniforms));
    if (scene.cell_view) {
        SDL_DrawGPUPrimitives(pass, cell_view_vertex_count_, 1, level_vertex_count_, 0);
    } else {
        SDL_DrawGPUPrimitives(pass, level_vertex_count_, 1, 0, 0);
    }

    for (const scene::SceneShip& ship : scene.ships) {
        vertex_uniforms.world_from_model = world_from_pose(ship.pose);
        SDL_PushGPUVertexUniformData(commands, 0, &vertex_uniforms, sizeof(vertex_uniforms));
        SDL_DrawGPUPrimitives(pass, ship_vertex_count_, 1, level_vertex_count_ + cell_view_vertex_count_, 0);
    }
    SDL_EndGPURenderPass(pass);
}

void Renderer::wait_for_frame() {
    check(SDL_WaitForGPUSwapchain(device_, window_), "SDL_WaitForGPUSwapchain");
}

void Renderer::draw_frame(const scene::SceneHistory& scenes, float fraction) {
    SDL_GPUCommandBuffer* commands = check(SDL_AcquireGPUCommandBuffer(device_), "SDL_AcquireGPUCommandBuffer");
    Target target;
    check(SDL_WaitAndAcquireGPUSwapchainTexture(commands, window_, &target.color, &target.width, &target.height),
          "SDL_WaitAndAcquireGPUSwapchainTexture");
    // There is no texture while the window is minimised.
    if (target.color != nullptr) {
        if (window_depth_width_ != target.width || window_depth_height_ != target.height) {
            SDL_ReleaseGPUTexture(device_, window_depth_);
            window_depth_ = create_target_texture(device_, kDepthFormat, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
                                                  target.width, target.height);
            window_depth_width_ = target.width;
            window_depth_height_ = target.height;
        }
        target.depth = window_depth_;
        draw_scene(commands, target, scene::blend(scenes, fraction));
    }
    check(SDL_SubmitGPUCommandBuffer(commands), "SDL_SubmitGPUCommandBuffer");
}

void Renderer::save_screenshot(const scene::SceneHistory& scenes, float fraction, const std::string& path) {
    SDL_Surface* image = draw_image(scene::blend(scenes, fraction));
    check(SDL_SavePNG(image, path.c_str()), "SDL_SavePNG");
    SDL_DestroySurface(image);
}

int Renderer::count_hole_pixels(const scene::Scene& scene) {
    SDL_Surface* image = draw_image(scene);
    // Red, green, blue, alpha. No wall can have this colour, because every wall is darker than full red and blue.
    constexpr Uint8 kHole[] = {255, 0, 255};
    int count = 0;
    for (int y = 0; y < image->h; ++y) {
        const Uint8* row = static_cast<const Uint8*>(image->pixels) + static_cast<std::ptrdiff_t>(y) * image->pitch;
        for (int x = 0; x < image->w; ++x) {
            count += std::memcmp(row + static_cast<std::ptrdiff_t>(x) * 4, kHole, sizeof kHole) == 0;
        }
    }
    SDL_DestroySurface(image);
    return count;
}

SDL_Surface* Renderer::draw_image(const scene::Scene& scene) {
    const SDL_GPUTextureFormat format = SDL_GetGPUSwapchainTextureFormat(device_, window_);
    constexpr Uint32 kBytesPerPixel = 4;
    constexpr Uint32 kByteCount = kScreenshotWidth * kScreenshotHeight * kBytesPerPixel;

    const Target target{
        .color = create_target_texture(device_, format, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, kScreenshotWidth,
                                       kScreenshotHeight),
        .depth = create_target_texture(device_, kDepthFormat, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
                                       kScreenshotWidth, kScreenshotHeight),
        .width = kScreenshotWidth,
        .height = kScreenshotHeight,
    };
    const SDL_GPUTransferBufferCreateInfo transfer_info{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, .size = kByteCount, .props = 0};
    SDL_GPUTransferBuffer* transfer =
        check(SDL_CreateGPUTransferBuffer(device_, &transfer_info), "SDL_CreateGPUTransferBuffer");

    SDL_GPUCommandBuffer* commands = check(SDL_AcquireGPUCommandBuffer(device_), "SDL_AcquireGPUCommandBuffer");
    draw_scene(commands, target, scene);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
    SDL_GPUTextureRegion source{};
    source.texture = target.color;
    source.w = kScreenshotWidth;
    source.h = kScreenshotHeight;
    source.d = 1;
    SDL_GPUTextureTransferInfo destination{};
    destination.transfer_buffer = transfer;
    SDL_DownloadFromGPUTexture(copy, &source, &destination);
    SDL_EndGPUCopyPass(copy);

    SDL_GPUFence* fence =
        check(SDL_SubmitGPUCommandBufferAndAcquireFence(commands), "SDL_SubmitGPUCommandBufferAndAcquireFence");
    check(SDL_WaitForGPUFences(device_, true, &fence, 1), "SDL_WaitForGPUFences");
    SDL_ReleaseGPUFence(device_, fence);

    void* pixels = check(SDL_MapGPUTransferBuffer(device_, transfer, false), "SDL_MapGPUTransferBuffer");
    SDL_Surface* mapped =
        check(SDL_CreateSurfaceFrom(static_cast<int>(kScreenshotWidth), static_cast<int>(kScreenshotHeight),
                                    SDL_GetPixelFormatFromGPUTextureFormat(format), pixels,
                                    static_cast<int>(kScreenshotWidth * kBytesPerPixel)),
              "SDL_CreateSurfaceFrom");
    // A copy, because the pixels go away with the transfer buffer.
    SDL_Surface* image = check(SDL_ConvertSurface(mapped, SDL_PIXELFORMAT_RGBA32), "SDL_ConvertSurface");

    SDL_DestroySurface(mapped);
    SDL_UnmapGPUTransferBuffer(device_, transfer);
    SDL_ReleaseGPUTransferBuffer(device_, transfer);
    SDL_ReleaseGPUTexture(device_, target.color);
    SDL_ReleaseGPUTexture(device_, target.depth);
    return image;
}

}  // namespace dr::render
