// The game. Without arguments it plays alone: a server and a client in one process, joined by a fake link.
//
//   dead_reckoning                          play alone
//   dead_reckoning --connect <address>      play on a dead_reckoning_server. The address is a name or numbers, with
//                                           ":" and a port behind it if the server is not on the usual one
//   dead_reckoning --screenshot <out.png>   fly the scripted input, save a picture of where it ends, and exit. Also
//                                           works together with --connect
//   dead_reckoning --fly-lap                fly the lap by itself, over and over, without a player. For having another
//                                           ship around: works together with --connect and --screenshot
//   dead_reckoning --check-holes            look around in every cell of the level, and fail if there is a hole

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "app/local_game.h"
#include "app/remote_game.h"
#include "client/device_input.h"
#include "client/lap_pilot.h"
#include "client/scripted_input.h"
#include "client/tick_clock.h"
#include "client/window.h"
#include "render/renderer.h"
#include "sim/tick.h"
#include "world/test_level.h"

namespace {

using namespace dr;
using Clock = std::chrono::steady_clock;

struct Arguments {
    // Empty: play alone.
    std::string address;
    std::uint16_t port = net::kDefaultPort;
    // Empty: a player at the controls.
    std::string screenshot_path;
    bool fly_lap = false;
    bool check_holes = false;
};

std::optional<Arguments> read_arguments(int argc, char** argv) {
    Arguments arguments;
    for (int i = 1; i < argc; ++i) {
        const std::string_view name = argv[i];
        if (name == "--check-holes") {
            arguments.check_holes = true;
        } else if (name == "--fly-lap") {
            arguments.fly_lap = true;
        } else if (name == "--screenshot" && i + 1 < argc) {
            arguments.screenshot_path = argv[++i];
        } else if (name == "--connect" && i + 1 < argc) {
            const std::string_view target = argv[++i];
            const std::size_t colon = target.find(':');
            arguments.address = target.substr(0, colon);
            if (colon != std::string_view::npos) {
                const char* const end = target.data() + target.size();
                const auto result = std::from_chars(target.data() + colon + 1, end, arguments.port);
                if (result.ec != std::errc{} || result.ptr != end) {
                    return std::nullopt;
                }
            }
        } else {
            return std::nullopt;
        }
    }
    return arguments;
}

std::unique_ptr<app::Game> start_game(const Arguments& arguments, const world::Level& level) {
    if (arguments.address.empty()) {
        return std::make_unique<app::LocalGame>(level, net::FakeLinkSettings{});
    }
    return std::make_unique<app::RemoteGame>(level, arguments.address, arguments.port);
}

// The points of the lap to fly by itself, or none if a player flies.
using Lap = std::vector<glm::vec3>;

// Without a game there is no ship to steer yet, and the input does not matter.
sim::Input fly_lap(const app::Game& game, const Lap& lap) {
    const std::optional<sim::Ship> ship = game.own_ship();
    return ship ? client::fly_lap(*ship, lap) : sim::Input{};
}

void play(client::Window& window, render::Renderer& renderer, app::Game& game, const Lap& lap) {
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
            game.tick(lap.empty() ? controls.input : fly_lap(game, lap), settings);
        }
        // There is nothing to show until the first tick.
        if (game.scenes().latest) {
            renderer.draw_frame(game.scenes(), tick_clock.fraction());
        }
    }
}

// One frame per tick, so the result does not depend on how fast this computer is. No faster than 60 ticks a second,
// because a server in another process keeps to the clock.
void fly_script(render::Renderer& renderer, app::Game& game, const Lap& lap, const std::string& screenshot_path) {
    constexpr int kScriptTicks = 2 * sim::kTicksPerSecond;
    constexpr float kLatestScene = 1.0f;

    const Clock::time_point start = Clock::now();
    for (int tick = 0; tick < kScriptTicks; ++tick) {
        std::this_thread::sleep_until(start + tick * std::chrono::duration<double>(sim::kTickSeconds));
        renderer.wait_for_frame();
        game.tick(lap.empty() ? client::scripted_input(tick) : fly_lap(game, lap), {.velocity_marker = true});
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
    const std::optional<Arguments> arguments = read_arguments(argc, argv);
    if (!arguments) {
        std::fputs(
            "usage: dead_reckoning [--connect <address>[:<port>]] [--fly-lap] [--screenshot <file.png>] | "
            "--check-holes\n",
            stderr);
        return 2;
    }
    const bool scripted = !arguments->screenshot_path.empty();
    try {
        const world::Level level = world::make_test_level();
        client::Window window(!scripted && !arguments->check_holes);
        render::Renderer renderer(window.handle(), level);
        if (arguments->check_holes) {
            return check_holes(renderer, level) ? 0 : 1;
        }
        const std::unique_ptr<app::Game> game = start_game(*arguments, level);
        const Lap lap = arguments->fly_lap ? world::test_level_lap() : Lap{};
        if (scripted) {
            fly_script(renderer, *game, lap, arguments->screenshot_path);
        } else {
            play(window, renderer, *game, lap);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "dead_reckoning: %s\n", error.what());
        return 1;
    }
    return 0;
}
