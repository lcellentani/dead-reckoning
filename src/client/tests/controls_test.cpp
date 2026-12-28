#include "client/controls.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include "client/mouse_motion.h"
#include "client/tick_clock.h"
#include "sim/spawn.h"
#include "sim/step.h"
#include "sim/tick.h"

// The Controls checks of M1 in docs/ROADMAP.md, and the Movement check on turning by keys.

using namespace dr;

namespace {

struct Player {
    client::KeyTurn key_turn;
    client::HeldKeys keys;
    client::PlayerSettings settings;
    sim::GameState state;

    Player() { sim::spawn_ship(state, {}); }

    // Returns how far the ship turned in this tick, in radians.
    float tick(glm::vec2 mouse_counts = glm::vec2{0.0f}) {
        const glm::quat before = state.ships[0].orientation;
        const client::ControlsTick controls = client::make_input(key_turn, keys, mouse_counts, settings);
        key_turn = controls.key_turn;
        state = sim::step(state, {controls.input}, {});
        const glm::quat change = glm::inverse(before) * state.ships[0].orientation;
        return 2.0f * std::asin(glm::length(glm::vec3{change.x, change.y, change.z}));
    }

    [[nodiscard]] glm::vec3 nose() const { return state.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f}; }
};

struct Swipe {
    float degrees = 0.0f;
    int ticks_until_still = 0;
};

// Moves the mouse evenly to the right by the same number of counts, whatever the frame rate and the time it takes.
Swipe swipe_right(double frames_per_second, double seconds) {
    const float counts = glm::radians(90.0f) / client::PlayerSettings{}.mouse_yaw;
    Player player;
    client::TickClock clock;
    client::MouseMotion mouse;
    Swipe swipe;
    const int frames = static_cast<int>(std::round(frames_per_second * seconds));
    for (int frame = 0; frame < frames + static_cast<int>(frames_per_second); ++frame) {
        const bool moving = frame < frames;
        if (moving) {
            mouse.this_frame.x += counts / static_cast<float>(frames);
        }
        const float before = clock.fraction();
        const int ticks_due = clock.advance(1.0 / frames_per_second);
        const auto motion = client::divide_mouse_motion(mouse, before, ticks_due, clock.fraction());
        mouse = motion.remaining;
        for (int i = 0; i < ticks_due; ++i) {
            const float turned = player.tick(i == 0 ? motion.first : motion.others);
            swipe.ticks_until_still += !moving && turned > 0.0f;
        }
    }
    CHECK(player.nose().x > 0.0f);
    swipe.degrees = glm::degrees(std::atan2(player.nose().x, -player.nose().z));
    return swipe;
}

}  // namespace

TEST_CASE("the same mouse distance gives the same angle, at any frame rate and hand speed") {
    for (const double frames_per_second : {60.0, 144.0, 240.0}) {
        for (const double seconds : {0.2, 1.0}) {
            CAPTURE(frames_per_second);
            CAPTURE(seconds);
            const Swipe swipe = swipe_right(frames_per_second, seconds);
            CHECK(swipe.degrees == doctest::Approx(90.0f).epsilon(0.01));
            CHECK(swipe.ticks_until_still <= 2);
        }
    }
}

TEST_CASE("mouse pitch and yaw have their own sensitivity, and pitch can be inverted") {
    client::PlayerSettings settings{.mouse_yaw = 0.001f, .mouse_pitch = 0.003f};
    // Right and towards the player.
    const glm::vec3 turn = client::make_input({}, {}, {1.0f, 1.0f}, settings).input.turn;
    CHECK(turn.y == doctest::Approx(-0.001f * 60.0f));
    CHECK(turn.x == doctest::Approx(-0.003f * 60.0f));
    settings.invert_mouse_pitch = true;
    const glm::vec3 inverted = client::make_input({}, {}, {1.0f, 1.0f}, settings).input.turn;
    CHECK(inverted.y == turn.y);
    CHECK(inverted.x == -turn.x);
}

TEST_CASE("after a turn or roll key is released, the ship stops within 0.15 s and never swings back") {
    for (const auto key : {&client::HeldKeys::nose_up, &client::HeldKeys::nose_left, &client::HeldKeys::roll_right}) {
        Player player;
        player.keys.*key = true;
        for (int i = 0; i < 30; ++i) {
            player.tick();
        }
        const glm::vec3 turning = player.key_turn.speed;
        CHECK(glm::length(turning) == doctest::Approx(2.5f).epsilon(0.01));

        player.keys.*key = false;
        int ticks = 0;
        while (player.tick() > 0.0f) {
            ++ticks;
            // Always slower than before, and always the same way.
            CHECK(glm::dot(player.key_turn.speed, turning) >= 0.0f);
            REQUIRE(ticks < 60);
        }
        CHECK(ticks * sim::kTickSeconds <= 0.15);
    }
}

TEST_CASE("the auto-level switch reaches the input") {
    CHECK_FALSE(client::make_input({}, {}, {}, {}).input.auto_level);
    CHECK(client::make_input({}, {}, {}, {.auto_level = true}).input.auto_level);
}
