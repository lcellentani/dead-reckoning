#include "sim/flight.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/trigonometric.hpp>

#include "one_ship.h"
#include "sim/tick.h"

// The Movement checks of M1 in docs/ROADMAP.md. The numbers here are the ones written there.

using namespace dr;
using test::kForward;
using test::one_ship;
using test::run_ticks;

namespace {

constexpr int kTwoSeconds = 2 * sim::kTicksPerSecond;
constexpr int kFiveSeconds = 5 * sim::kTicksPerSecond;

float speed(const sim::GameState& state) {
    return glm::length(state.ships[0].velocity);
}

float top_speed_with(glm::vec3 move) {
    return speed(run_ticks(one_ship(), {.move = move}, kFiveSeconds));
}

sim::GameState rolled_by(float degrees) {
    sim::GameState state = one_ship();
    state.ships[0].orientation = glm::angleAxis(glm::radians(degrees), glm::vec3{0.0f, 0.0f, 1.0f});
    return state;
}

// How far the ship's right side points up or down in the world. Zero is level.
float degrees_off_level(const sim::GameState& state) {
    const glm::vec3 right = state.ships[0].orientation * glm::vec3{1.0f, 0.0f, 0.0f};
    return glm::degrees(std::asin(glm::clamp(right.y, -1.0f, 1.0f)));
}

}  // namespace

TEST_CASE("top speed is 29 m/s ahead, 80% of that sideways and up and down, and 65% in reverse") {
    CHECK(top_speed_with({0.0f, 0.0f, -1.0f}) == doctest::Approx(29.0f).epsilon(0.01));
    CHECK(top_speed_with({1.0f, 0.0f, 0.0f}) == doctest::Approx(23.2f).epsilon(0.01));
    CHECK(top_speed_with({0.0f, -1.0f, 0.0f}) == doctest::Approx(23.2f).epsilon(0.01));
    CHECK(top_speed_with({0.0f, 0.0f, 1.0f}) == doctest::Approx(18.85f).epsilon(0.01));
}

TEST_CASE("axes add up: all three together reach 1.5 times the forward top speed") {
    CHECK(top_speed_with({1.0f, 1.0f, -1.0f}) == doctest::Approx(1.5f * 29.0f).epsilon(0.05));
}

TEST_CASE("the launch: half of top speed in 0.28 s and 90% in 0.92 s") {
    sim::GameState state = one_ship();
    double seconds_to_half = 0.0;
    double seconds_to_ninety = 0.0;
    float previous = 0.0f;
    for (int tick = 1; seconds_to_ninety == 0.0; ++tick) {
        REQUIRE(tick < kFiveSeconds);
        state = run_ticks(state, kForward, 1);
        // Between two ticks, because one tick is already 6% of the first number.
        const auto seconds_at = [&](float wanted) {
            return (tick - 1 + static_cast<double>((wanted - previous) / (speed(state) - previous))) *
                   sim::kTickSeconds;
        };
        if (seconds_to_half == 0.0 && speed(state) >= 14.5f) {
            seconds_to_half = seconds_at(14.5f);
        }
        if (speed(state) >= 26.1f) {
            seconds_to_ninety = seconds_at(26.1f);
        }
        previous = speed(state);
    }
    CHECK(seconds_to_half == doctest::Approx(0.28).epsilon(0.05));
    CHECK(seconds_to_ninety == doctest::Approx(0.92).epsilon(0.05));
}

TEST_CASE("the glide: 11.1 m in 1.57 s, and then complete rest") {
    sim::GameState state = run_ticks(one_ship(), kForward, kFiveSeconds);
    const glm::vec3 released_at = state.ships[0].position;
    int ticks = 0;
    while (speed(state) >= 0.02f * 29.0f) {
        state = run_ticks(state, {}, 1);
        ++ticks;
        REQUIRE(ticks < kFiveSeconds);
    }
    CHECK(ticks * sim::kTickSeconds == doctest::Approx(1.57).epsilon(0.05));
    CHECK(glm::distance(state.ships[0].position, released_at) == doctest::Approx(11.1f).epsilon(0.05));

    state = run_ticks(state, {}, sim::kTicksPerSecond);
    CHECK(state.ships[0].velocity == glm::vec3{0.0f});
}

TEST_CASE("turning the nose during a glide does not turn the glide") {
    sim::GameState state = run_ticks(one_ship(), kForward, kTwoSeconds);
    state = run_ticks(state, {.turn = {0.0f, 3.0f, 0.0f}}, 30);
    const glm::vec3 nose = state.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f};
    CHECK(nose.x < -0.9f);
    CHECK(glm::distance(glm::normalize(state.ships[0].velocity), {0.0f, 0.0f, -1.0f}) < 1e-4f);
}

TEST_CASE("an input beyond the -1..1 range gives no extra speed") {
    CHECK(top_speed_with({50.0f, 0.0f, 0.0f}) == doctest::Approx(top_speed_with({1.0f, 0.0f, 0.0f})));
}

TEST_CASE("a ship turns around its own axes, by the right-hand rule") {
    const sim::GameState yawed = run_ticks(one_ship(), {.turn = {0.0f, 2.5f, 0.0f}}, 10);
    const glm::vec3 nose = yawed.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f};
    CHECK(nose.x < -0.1f);

    // After a quarter roll, "nose up" must swing the nose towards the ship's own up, which is now sideways.
    const sim::GameState rolled = run_ticks(rolled_by(90.0f), {.turn = {2.5f, 0.0f, 0.0f}}, 10);
    const glm::vec3 rolled_nose = rolled.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f};
    CHECK(rolled_nose.x < -0.1f);
    CHECK(rolled_nose.y == doctest::Approx(0.0f).epsilon(1e-3));
}

TEST_CASE("without auto-level a rolled ship stays rolled") {
    CHECK(degrees_off_level(run_ticks(rolled_by(90.0f), {}, kTwoSeconds)) == doctest::Approx(90.0f).epsilon(0.01));
}

TEST_CASE("auto-level takes a ship rolled by 90 degrees to level within 2 s, without overshooting") {
    for (const float start : {90.0f, -90.0f}) {
        CAPTURE(start);
        sim::GameState state = rolled_by(start);
        float previous = std::abs(start);
        for (int tick = 0; tick < kTwoSeconds; ++tick) {
            state = run_ticks(state, {.auto_level = true}, 1);
            // On the side it started on, and never further away.
            const float left = degrees_off_level(state) * (start > 0.0f ? 1.0f : -1.0f);
            CHECK(left > -0.01f);
            CHECK(left < previous + 0.01f);
            previous = left;
        }
        CHECK(previous < 1.0f);
    }
}

TEST_CASE("auto-level leaves the ship alone while the player rolls, or with the nose straight up") {
    const sim::Input rolling{.turn = {0.0f, 0.0f, 1.0f}};
    sim::Input rolling_with_level = rolling;
    rolling_with_level.auto_level = true;
    CHECK(run_ticks(one_ship(), rolling, 30).ships[0].orientation ==
          run_ticks(one_ship(), rolling_with_level, 30).ships[0].orientation);

    for (const float pitch : {90.0f, -90.0f}) {
        sim::GameState upright = one_ship();
        upright.ships[0].orientation = glm::angleAxis(glm::radians(pitch), glm::vec3{1.0f, 0.0f, 0.0f});
        const glm::quat before = upright.ships[0].orientation;
        const glm::quat after = run_ticks(upright, {.auto_level = true}, kTwoSeconds).ships[0].orientation;
        CHECK(std::abs(glm::dot(before, after)) > 0.99999f);
    }
}
