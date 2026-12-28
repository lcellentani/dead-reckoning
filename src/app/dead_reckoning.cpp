// The game: a server and a client in one process, joined by a fake link.
//
//   dead_reckoning                        play
//   dead_reckoning --screenshot out.png   fly the scripted input, save a picture of where it ends, and exit

#include <chrono>
#include <cstdio>
#include <exception>
#include <string>
#include <string_view>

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
        const client::MotionPerTick motion =
            client::divide_mouse_motion(devices.mouse, fraction_before, ticks_due, tick_clock.fraction());
        for (int i = 0; i < ticks_due; ++i) {
            const glm::vec2 mouse_counts = i == 0 ? motion.first : motion.others;
            game.tick(client::make_input(key_turn, devices.keys, mouse_counts, settings), settings);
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
        game.tick(client::scripted_input(tick));
        renderer.draw_frame(game.scenes(), kLatestScene);
    }
    renderer.save_screenshot(game.scenes(), kLatestScene, screenshot_path);
}

}  // namespace

int main(int argc, char** argv) {
    const bool scripted = argc == 3 && std::string_view(argv[1]) == "--screenshot";
    if (argc != 1 && !scripted) {
        std::fputs("usage: dead_reckoning [--screenshot <file.png>]\n", stderr);
        return 2;
    }
    try {
        const world::Level level = world::make_test_level();
        app::LocalGame game(level, {});
        client::Window window;
        render::Renderer renderer(window.handle(), level);
        if (scripted) {
            fly_script(renderer, game, argv[2]);
        } else {
            play(window, renderer, game);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "dead_reckoning: %s\n", error.what());
        return 1;
    }
    return 0;
}
