#include "app/local_game.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <optional>
#include <vector>

#include "client/lap_pilot.h"
#include "client/scripted_input.h"
#include "client/tick_clock.h"
#include "scene/scene_history.h"
#include "sim/tick.h"
#include "world/test_level.h"

using namespace dr;

namespace {

const sim::Input kForward{.move = {0.0f, 0.0f, -1.0f}};

glm::vec3 latest_camera(const app::LocalGame& game) {
    return game.scenes().latest.value().camera.position;
}

}  // namespace

TEST_CASE("with no latency, an input is visible in the Scene of the same tick") {
    const world::Level level = world::make_test_level();
    app::LocalGame game(level, {});
    game.tick(kForward);
    CHECK(latest_camera(game) != level.spawn_spots.front().position);
}

TEST_CASE("with latency, an input becomes visible one round trip later") {
    const world::Level level = world::make_test_level();
    // Two and a half ticks each way. The server uses the input on the third tick after it was sent, and the client
    // sees the result on the third tick after that.
    app::LocalGame game(level, {.latency_seconds = 2.5 * sim::kTickSeconds});
    int ticks_until_visible = 0;
    while (!game.scenes().latest || latest_camera(game) == level.spawn_spots.front().position) {
        game.tick(kForward);
        ++ticks_until_visible;
        REQUIRE(ticks_until_visible < 100);
    }
    CHECK(ticks_until_visible == 7);
}

TEST_CASE("on a bad network the camera still gets there, and never jumps backwards") {
    app::LocalGame game(world::Level{}, {.latency_seconds = 0.05, .jitter_seconds = 0.02, .loss = 0.05, .seed = 7});
    // Until then it only shows that it is looking for the server.
    do {
        game.tick(kForward);
    } while (!game.scenes().latest->hud.message.empty());
    const float start = latest_camera(game).z;
    float previous = start;
    for (int i = 0; i < 300; ++i) {
        game.tick(kForward);
        CHECK(latest_camera(game).z <= previous);
        previous = latest_camera(game).z;
    }
    // Five seconds at 29 m/s, less the 11.6 m that the launch costs, give or take a few ticks lost on the way.
    CHECK(start - previous > 130.0f);
    CHECK(start - previous < 138.0f);
}

TEST_CASE("on a bad network the lap pilot still flies the lap") {
    const std::vector<glm::vec3> lap = world::test_level_lap();
    app::LocalGame game(world::make_test_level(),
                        {.latency_seconds = 0.05, .jitter_seconds = 0.02, .loss = 0.05, .seed = 7});
    // Without the first point, because the ship starts next to it.
    std::size_t next = 1;
    int ticks = 0;
    while (next < lap.size()) {
        const std::optional<sim::Ship> ship = game.own_ship();
        game.tick(ship ? client::fly_lap(*ship, lap) : sim::Input{});
        next += ship && glm::distance(ship->position, lap[next]) < 5.0f;
        REQUIRE(++ticks < 30 * sim::kTicksPerSecond);
    }
}

TEST_CASE("the same script gives the same flight every time") {
    const auto fly = [] {
        app::LocalGame game(world::make_test_level(), {});
        for (int tick = 0; tick < 120; ++tick) {
            game.tick(client::scripted_input(tick));
        }
        return latest_camera(game);
    };
    CHECK(fly() == fly());
}

// The camera must move and turn in proportion to the time between frames. If it does not, the picture stutters. This
// covers our own arithmetic only: it cannot see frames that reach the screen late.
TEST_CASE("at constant speed the camera moves and turns evenly at any frame rate") {
    constexpr float kTurnSpeed = 1.0f;  // rad/s
    const std::function<double(int)> frame_seconds_choices[] = {
        [](int) { return 1.0 / 60.0; },
        [](int) { return 1.0 / 144.0; },
        [](int) { return 1.0 / 25.0; },
        [](int frame) { return 0.012 + 0.009 * std::sin(frame * 1.7); },
    };
    for (const auto& frame_seconds : frame_seconds_choices) {
        // Empty space. Flying and turning are separate games, because a turning ship flies a curve.
        app::LocalGame flying(world::Level{}, {});
        app::LocalGame turning(world::Level{}, {});
        for (int i = 0; i < 5 * sim::kTicksPerSecond; ++i) {
            flying.tick(kForward);
        }
        client::TickClock clock;
        glm::vec3 previous_position{0.0f};
        glm::vec3 previous_nose{0.0f};
        double worst_metres = 0.0;
        double worst_radians = 0.0;
        for (int frame = 0; frame < 500; ++frame) {
            const double seconds = frame_seconds(frame);
            for (int i = clock.advance(seconds); i > 0; --i) {
                flying.tick(kForward);
                turning.tick({.turn = {0.0f, kTurnSpeed, 0.0f}});
            }
            if (!turning.scenes().latest) {
                continue;
            }
            const glm::vec3 position = scene::blend(flying.scenes(), clock.fraction()).camera.position;
            const glm::vec3 nose =
                scene::blend(turning.scenes(), clock.fraction()).camera.orientation * glm::vec3{0.0f, 0.0f, -1.0f};
            // The first few frames have only one Scene to show, so the camera has not started moving yet.
            if (frame > 10) {
                const double moved = glm::distance(position, previous_position);
                worst_metres = std::max(worst_metres, std::abs(moved - 29.0 * seconds));
                const double turned = std::asin(glm::length(glm::cross(nose, previous_nose)));
                worst_radians = std::max(worst_radians, std::abs(turned - kTurnSpeed * seconds));
            }
            previous_position = position;
            previous_nose = nose;
        }
        // Too small to see at 60 frames per second.
        CHECK(worst_metres < 0.001);
        CHECK(glm::degrees(worst_radians) < 0.01);
    }
}
