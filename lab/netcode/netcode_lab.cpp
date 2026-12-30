// The netcode lab's window: sliders for the network, and two dots to see what it does to them.
//
//   netcode_lab                                        play
//   netcode_lab --screenshot out.png 40 [technique]    hold RIGHT from tick 31 to 60 of a fixed script, save a picture
//                                                      after tick 40, and exit. Different ticks make a series.
//                                                      The technique is "prediction" or "interpolation".
//
// This file only runs the window and the clock. What happens to the dots is decided elsewhere:
//
//   lab.cpp             one tick, both sides, in order: input, server, snapshot. Start here
//   client.cpp          what the client sends, what it remembers, and where it draws the dots
//                       Also which moment of the past the remote dot shows: advance_shown_tick()
//   reconcile.cpp       how the client corrects its prediction
//   interpolate.cpp     where the remote dot was at that moment, between two snapshots
//   server.cpp          where the dots really are, and what happens when an input is missing
//   messages.h          what an input and a snapshot contain
//   dots.cpp            how a dot moves
//   remote_player.cpp   what the other player does
//   draw_lab.cpp        the sliders, the switches and the picture. It decides nothing
//
// Latency, jitter and loss are the game's own: src/net/fake_link.cpp.

// We have an ordinary main(), so SDL must not replace it with its own.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>
#include <string_view>

#include "client/tick_clock.h"
#include "draw_lab.h"
#include "lab.h"

namespace {

using namespace dr;

// SDL reports failure as a null pointer or false.
template <typename T>
T check(T result, const char* what) {
    if (!result) {
        throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
    }
    return result;
}

// Owns SDL, the window and Dear ImGui.
//
// It draws with SDL's simple 2D renderer and not with the game's `render`, which only knows Scenes and levels.
class LabWindow {
public:
    explicit LabWindow(bool visible) {
        SDL_SetMainReady();
        check(SDL_Init(SDL_INIT_VIDEO), "SDL_Init");
        check(
            SDL_CreateWindowAndRenderer("Netcode lab", 1280, 640,
                                        SDL_WINDOW_RESIZABLE | (visible ? 0 : SDL_WINDOW_HIDDEN), &window_, &renderer_),
            "SDL_CreateWindowAndRenderer");
        // Wait for the display's refresh, so that frames are evenly spaced.
        check(SDL_SetRenderVSync(renderer_, 1), "SDL_SetRenderVSync");

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        // ImGui would otherwise save window positions to a file in the working directory.
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetStyle().FontSizeBase = 18.0f;
        ImGui_ImplSDL3_InitForSDLRenderer(window_, renderer_);
        ImGui_ImplSDLRenderer3_Init(renderer_);
    }

    ~LabWindow() {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        SDL_DestroyRenderer(renderer_);
        SDL_DestroyWindow(window_);
        SDL_Quit();
    }

    LabWindow(const LabWindow&) = delete;
    LabWindow& operator=(const LabWindow&) = delete;

    // Everything drawn with ImGui after this ends up in the next show() or save_picture().
    void begin_frame() {
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
    }

    void show() {
        draw();
        SDL_RenderPresent(renderer_);
    }

    void save_picture(const std::string& path) {
        draw();
        SDL_Surface* image = check(SDL_RenderReadPixels(renderer_, nullptr), "SDL_RenderReadPixels");
        const bool saved = SDL_SavePNG(image, path.c_str());
        SDL_DestroySurface(image);
        check(saved, "SDL_SavePNG");
    }

private:
    void draw() {
        ImGui::Render();
        SDL_SetRenderDrawColor(renderer_, 24, 26, 32, 255);
        SDL_RenderClear(renderer_);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
    }

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
};

// Hands events to ImGui, which keeps track of the mouse and keys. Returns false when the player wants to quit.
bool handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
            return false;
        }
    }
    return true;
}

// -1, 0 or 1. ImGui lets go of all keys when the window loses focus.
float held_direction() {
    const bool right = ImGui::IsKeyDown(ImGuiKey_RightArrow) || ImGui::IsKeyDown(ImGuiKey_D);
    const bool left = ImGui::IsKeyDown(ImGuiKey_LeftArrow) || ImGui::IsKeyDown(ImGuiKey_A);
    return (right ? 1.0f : 0.0f) - (left ? 1.0f : 0.0f);
}

void play(LabWindow& window) {
    using Clock = std::chrono::steady_clock;

    lab::Controls controls;
    lab::Lab lab(lab::to_link_settings(controls.link));
    client::TickClock tick_clock;
    Clock::time_point last_frame = Clock::now();

    while (handle_events()) {
        const Clock::time_point now = Clock::now();
        const double frame_seconds = std::chrono::duration<double>(now - last_frame).count();
        last_frame = now;

        window.begin_frame();
        controls = lab::draw_controls(controls);
        lab.change_link(lab::to_link_settings(controls.link));

        const float direction = held_direction();
        const int ticks_due = tick_clock.advance(frame_seconds);
        for (int i = 0; i < ticks_due; ++i) {
            lab.tick(direction, controls.techniques);
        }
        lab::draw_dots(lab::blend(lab.previous(), lab.latest(), tick_clock.fraction()), direction);
        window.show();
    }
}

void save_script_picture(LabWindow& window, const std::string& path, int ticks, const lab::Techniques& techniques) {
    constexpr int kKeyDownTick = 30;
    constexpr int kKeyUpTick = 60;

    const lab::Controls controls{.link = {}, .techniques = techniques};
    lab::Lab lab(lab::to_link_settings(controls.link));
    float direction = 0.0f;
    for (int tick = 0; tick < ticks; ++tick) {
        direction = tick >= kKeyDownTick && tick < kKeyUpTick ? 1.0f : 0.0f;
        lab.tick(direction, techniques);
    }
    // Twice, because ImGui measures a window on its first frame and only shows it on the second.
    for (int frame = 0; frame < 2; ++frame) {
        window.begin_frame();
        // Nobody can use the controls here, so there is nothing to keep.
        static_cast<void>(lab::draw_controls(controls));
        lab::draw_dots(lab.latest(), direction);
        window.save_picture(path);
    }
}

}  // namespace

int main(int argc, char** argv) {
    const bool predicting = argc == 5 && std::string_view(argv[4]) == "prediction";
    const bool interpolating = argc == 5 && std::string_view(argv[4]) == "interpolation";
    const bool scripted = (argc == 4 || predicting || interpolating) && std::string_view(argv[1]) == "--screenshot";
    if (argc != 1 && !scripted) {
        std::fputs("usage: netcode_lab [--screenshot <file.png> <tick> [prediction|interpolation]]\n", stderr);
        return 2;
    }
    try {
        LabWindow window(!scripted);
        if (scripted) {
            save_script_picture(window, argv[2], std::atoi(argv[3]),
                                {.prediction = predicting, .interpolation = interpolating});
        } else {
            play(window);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "netcode_lab: %s\n", error.what());
        return 1;
    }
    return 0;
}
