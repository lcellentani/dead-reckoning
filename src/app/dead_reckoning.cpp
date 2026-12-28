// The game: a server and a client in one process, joined by a fake link.
//
//   dead_reckoning                        play
//   dead_reckoning --screenshot out.png   fly the scripted input, save a picture of where it ends, and exit
//   dead_reckoning --check-holes          look around in every cell of the level, and fail if there is a hole

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "app/local_game.h"
#include "client/device_input.h"
#include "client/scripted_input.h"
#include "client/tick_clock.h"
#include "client/window.h"
#include "render/renderer.h"
#include "sim/tick.h"
#include "world/test_level.h"

namespace {

using namespace dr;

void play(client::Window& window, render::Renderer& renderer, app::LocalGame& game) {
    using Clock = std::chrono::steady_clock;

    client::DeviceInput devices;
    client::KeyTurn key_turn;
    client::PlayerSettings settings;
    sim::Flight flight;
    client::TickClock tick_clock;
    Clock::time_point last_frame = Clock::now();

    while (true) {
        renderer.wait_for_frame();
        const Clock::time_point now = Clock::now();
        const double frame_seconds = std::chrono::duration<double>(now - last_frame).count();
        last_frame = now;

        client::collect_events(devices, window);
        if (devices.quit_requested) {
            return;
        }
        for (const client::Adjustment adjustment : devices.adjustments) {
            client::adjust(adjustment, flight, settings);
            game.set_flight(flight);
        }

        const float fraction_before = tick_clock.fraction();
        const int ticks_due = tick_clock.advance(frame_seconds);
        const client::DividedMotion motion =
            client::divide_mouse_motion(devices.mouse, fraction_before, ticks_due, tick_clock.fraction());
        devices.mouse = motion.remaining;
        for (int i = 0; i < ticks_due; ++i) {
            const glm::vec2 mouse_counts = i == 0 ? motion.first : motion.others;
            const client::ControlsTick controls = client::make_input(key_turn, devices.keys, mouse_counts, settings);
            key_turn = controls.key_turn;
            game.tick(controls.input, settings);
        }
        // There is nothing to show until the first snapshot arrives.
        if (game.scenes().latest) {
            renderer.draw_frame(game.scenes(), tick_clock.fraction());
        }
    }
}

// One frame per tick, whatever the real time, so the result does not depend on how fast this computer is.
void fly_script(render::Renderer& renderer, app::LocalGame& game, const std::string& screenshot_path) {
    constexpr int kScriptTicks = 2 * sim::kTicksPerSecond;
    constexpr float kLatestScene = 1.0f;

    for (int tick = 0; tick < kScriptTicks; ++tick) {
        renderer.wait_for_frame();
        game.tick(client::scripted_input(tick), {.velocity_marker = true});
        renderer.draw_frame(game.scenes(), kLatestScene);
    }
    renderer.save_screenshot(game.scenes(), kLatestScene, screenshot_path);
}

// Returns whether the level is closed as far as the eye can see.
bool check_holes(render::Renderer& renderer, const world::Level& level) {
    constexpr glm::vec3 kUp{0.0f, 1.0f, 0.0f};
    constexpr glm::vec3 kRight{1.0f, 0.0f, 0.0f};
    // Straight up and down, and all around at three heights. Together they cover every direction.
    std::vector<glm::quat> directions{glm::angleAxis(glm::radians(90.0f), kRight),
                                      glm::angleAxis(glm::radians(-90.0f), kRight)};
    for (const float yaw : {0.0f, 90.0f, 180.0f, 270.0f}) {
        for (const float pitch : {-50.0f, 0.0f, 50.0f}) {
            directions.push_back(glm::angleAxis(glm::radians(yaw), kUp) * glm::angleAxis(glm::radians(pitch), kRight));
        }
    }
    int views_with_holes = 0;
    for (std::size_t cell = 0; cell < level.cells.size(); ++cell) {
        for (const glm::quat& direction : directions) {
            const scene::Scene scene{
                .camera = {.position = world::middle_of(level.cells[cell]), .orientation = direction}, .ships = {}};
            if (const int pixels = renderer.count_hole_pixels(scene); pixels > 0) {
                std::fprintf(stderr, "dead_reckoning: %d pixels show a hole, seen from cell %zu\n", pixels, cell);
                ++views_with_holes;
            }
        }
    }
    std::printf("looked in %zu directions from each of %zu cells: %d views with holes\n", directions.size(),
                level.cells.size(), views_with_holes);
    return views_with_holes == 0;
}

}  // namespace

int main(int argc, char** argv) {
    const bool scripted = argc == 3 && std::string_view(argv[1]) == "--screenshot";
    const bool checking = argc == 2 && std::string_view(argv[1]) == "--check-holes";
    if (argc != 1 && !scripted && !checking) {
        std::fputs("usage: dead_reckoning [--screenshot <file.png> | --check-holes]\n", stderr);
        return 2;
    }
    try {
        const world::Level level = world::make_test_level();
        app::LocalGame game(level, {});
        client::Window window(!scripted && !checking);
        render::Renderer renderer(window.handle(), level);
        if (scripted) {
            fly_script(renderer, game, argv[2]);
        } else if (checking) {
            return check_holes(renderer, level) ? 0 : 1;
        } else {
            play(window, renderer, game);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "dead_reckoning: %s\n", error.what());
        return 1;
    }
    return 0;
}
