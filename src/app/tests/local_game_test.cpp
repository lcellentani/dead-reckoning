#include "app/local_game.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <glm/geometric.hpp>

#include "client/scripted_input.h"
#include "client/tick_clock.h"
#include "scene/scene_history.h"
#include "sim/tick.h"
#include "world/test_room.h"

using namespace dr;

namespace {

const sim::Input kForward{.move = {0.0f, 0.0f, -1.0f}};

glm::vec3 latest_camera(const app::LocalGame& game) {
    return game.scenes().latest.value().camera.position;
}

}  // namespace

TEST_CASE("with no latency, an input is visible in the Scene of the same tick") {
    const world::Level level = world::make_test_room();
    app::LocalGame game(level, {});
    game.tick(kForward);
    CHECK(latest_camera(game).z < level.spawn_position.z);
}

TEST_CASE("with latency, an input becomes visible one round trip later") {
    const world::Level level = world::make_test_room();
    // Two and a half ticks each way. The server uses the input on the third tick after it was sent, and the client
    // sees the result on the third tick after that.
    app::LocalGame game(level, {.latency_seconds = 2.5 * sim::kTickSeconds});
    int ticks_until_visible = 0;
    while (!game.scenes().latest || latest_camera(game) == level.spawn_position) {
        game.tick(kForward);
        ++ticks_until_visible;
        REQUIRE(ticks_until_visible < 100);
    }
    CHECK(ticks_until_visible == 7);
}

TEST_CASE("on a bad network the camera still gets there, and never jumps backwards") {
    app::LocalGame game(world::make_test_room(),
                        {.latency_seconds = 0.05, .jitter_seconds = 0.02, .loss = 0.05, .seed = 7});
    while (!game.scenes().latest) {
        game.tick(kForward);
    }
    const float start = latest_camera(game).z;
    float previous = start;
    for (int i = 0; i < 300; ++i) {
        game.tick(kForward);
        CHECK(latest_camera(game).z <= previous);
        previous = latest_camera(game).z;
    }
    // Five seconds at 6 m/s, give or take a few ticks lost on the way.
    CHECK(start - previous > 29.0f);
    CHECK(start - previous < 31.0f);
}

TEST_CASE("the same script gives the same flight every time") {
    const auto fly = [] {
        app::LocalGame game(world::make_test_room(), {});
        for (int tick = 0; tick < 120; ++tick) {
            game.tick(client::scripted_input(tick));
        }
        return latest_camera(game);
    };
    CHECK(fly() == fly());
}

// The camera must move in proportion to the time between frames. If it does not, the picture stutters. This covers our
// own arithmetic only: it cannot see frames that reach the screen late.
TEST_CASE("at constant speed the camera moves evenly at any frame rate") {
    const std::function<double(int)> frame_seconds_choices[] = {
        [](int) { return 1.0 / 60.0; },
        [](int) { return 1.0 / 144.0; },
        [](int) { return 1.0 / 25.0; },
        [](int frame) { return 0.012 + 0.009 * std::sin(frame * 1.7); },
    };
    for (const auto& frame_seconds : frame_seconds_choices) {
        app::LocalGame game(world::make_test_room(), {});
        client::TickClock clock;
        glm::vec3 previous{0.0f};
        double worst_error = 0.0;
        for (int frame = 0; frame < 500; ++frame) {
            const double seconds = frame_seconds(frame);
            for (int i = clock.advance(seconds); i > 0; --i) {
                game.tick(kForward);
            }
            if (!game.scenes().latest) {
                continue;
            }
            const glm::vec3 camera = scene::blend(game.scenes(), clock.fraction()).camera.position;
            // The first few frames have only one Scene to show, so the camera has not started moving yet.
            if (frame > 10) {
                const double moved = glm::distance(camera, previous);
                worst_error = std::max(worst_error, std::abs(moved - 6.0 * seconds));
            }
            previous = camera;
        }
        // Metres. Even 1 mm at 60 frames per second is too small to see.
        CHECK(worst_error < 0.001);
    }
}
