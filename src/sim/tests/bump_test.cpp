#include "sim/bump.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <random>
#include <vector>

#include "sim/flight.h"
#include "sim/step.h"
#include "sim/tick.h"
#include "sim/wall_hit.h"
#include "world/collision.h"
#include "world/level_builder.h"
#include "world/test_level.h"

using namespace dr;

namespace {

constexpr float kTouching = 2.0f * sim::kShipRadius;
const sim::Input kPlusX{.move = {1.0f, 0.0f, 0.0f}};
const sim::Input kMinusX{.move = {-1.0f, 0.0f, 0.0f}};

// No drag, so that the bump is the only thing that changes a velocity.
sim::GameState two_ships(glm::vec3 position_0, glm::vec3 velocity_0, glm::vec3 position_1, glm::vec3 velocity_1) {
    sim::GameState state;
    state.flight.drag = 0.0f;
    state.ships[0] = {.active = true, .position = position_0, .velocity = velocity_0};
    state.ships[1] = {.active = true, .position = position_1, .velocity = velocity_1};
    return state;
}

float distance_between(const sim::GameState& state) {
    return glm::distance(state.ships[0].position, state.ships[1].position);
}

// 60 m in every direction around the origin, without obstacles.
world::Level big_room() {
    world::Level level;
    world::add_room(level.cells, world::box_around({}, glm::vec3{60.0f}), {}, {},
                    {.walls = glm::vec3{0.5f}, .obstacles = glm::vec3{0.5f}});
    world::connect_portals(level.cells);
    return level;
}

}  // namespace

TEST_CASE("a ship that hits a resting one keeps a sixth of its speed, and they part at 65% of it") {
    for (const float speed : {2.0f, 14.0f, 29.0f, 43.0f}) {
        CAPTURE(speed);
        sim::GameState state = two_ships({-10.0f, 0.0f, 0.0f}, {speed, 0.0f, 0.0f}, {}, {});
        for (int tick = 0; tick < 6 * sim::kTicksPerSecond; ++tick) {
            state = sim::step(state, {}, {});
            REQUIRE(distance_between(state) > kTouching - 0.001f);
        }
        const float first = state.ships[0].velocity.x;
        const float second = state.ships[1].velocity.x;
        CHECK(second - first == doctest::Approx(0.65f * speed).epsilon(0.05));
        CHECK(first == doctest::Approx(speed / 6.0f).epsilon(0.06));
        CHECK(first + second == doctest::Approx(speed).epsilon(0.001));
    }
}

TEST_CASE("two ships that meet head-on at full speed never pass through each other") {
    const float speed = sim::Flight{}.top_speed;
    // The tick in which they meet can start anywhere, so try many distances.
    for (int i = 0; i < 100; ++i) {
        const float start = 5.0f + 0.01f * static_cast<float>(i);
        sim::GameState state =
            two_ships({-start, 0.0f, 0.0f}, {speed, 0.0f, 0.0f}, {start, 0.0f, 0.0f}, {-speed, 0.0f, 0.0f});
        for (int tick = 0; tick < sim::kTicksPerSecond; ++tick) {
            state = sim::step(state, {}, {});
        }
        CHECK(state.ships[0].velocity.x == doctest::Approx(-0.65f * speed).epsilon(0.05));
        CHECK(state.ships[1].velocity.x == doctest::Approx(0.65f * speed).epsilon(0.05));
        CHECK(state.ships[0].position.x < state.ships[1].position.x);
    }
}

TEST_CASE("a glancing bump leaves the speed past each other alone, and turns neither ship") {
    sim::GameState state =
        two_ships({-1.0f, 0.0f, 0.0f}, {3.0f, 5.0f, 20.0f}, {1.9f, 0.0f, 0.0f}, {-3.0f, -5.0f, -20.0f});
    const glm::vec3 before = state.ships[0].velocity;
    state.ships = sim::bump_ships(state.ships, {});
    CHECK(state.ships[0].velocity.y == before.y);
    CHECK(state.ships[0].velocity.z == before.z);
    CHECK(state.ships[0].velocity.x < 0.0f);
    CHECK(state.ships[0].orientation == sim::Ship{}.orientation);
}

TEST_CASE("ships in exactly the same place part, and a free slot bumps nobody") {
    sim::GameState state = two_ships({}, {}, {}, {});
    state.ships = sim::bump_ships(state.ships, {});
    CHECK(distance_between(state) == doctest::Approx(kTouching).epsilon(0.001));

    state = two_ships({}, {}, {1.0f, 0.0f, 0.0f}, {});
    state.ships[1].active = false;
    CHECK(sim::bump_ships(state.ships, {}) == state.ships);
}

TEST_CASE("a ship pressed against a wall by another stays inside, and both can leave again") {
    const world::Level level = big_room();
    const float at_wall = 30.0f - sim::kShipRadius;
    sim::GameState state;
    state.ships[0] = {.active = true, .position = {10.0f, 0.0f, 0.0f}};
    state.ships[1] = {.active = true, .position = {at_wall, 0.0f, 0.0f}};
    sim::ShipInputs inputs{};
    inputs[0] = kPlusX;
    for (int tick = 0; tick < 5 * sim::kTicksPerSecond; ++tick) {
        state = sim::step(state, inputs, level);
        REQUIRE(state.ships[1].position.x < at_wall + 0.001f);
        REQUIRE(distance_between(state) > kTouching - 0.01f);
    }
    // The first ship holds the second against the wall, and neither shakes.
    const sim::GameState next = sim::step(state, inputs, level);
    CHECK(glm::distance(next.ships[0].position, state.ships[0].position) < 0.001f);
    CHECK(glm::distance(next.ships[1].position, state.ships[1].position) < 0.001f);

    inputs[0] = kMinusX;
    inputs[1] = kMinusX;
    for (int tick = 0; tick < sim::kTicksPerSecond; ++tick) {
        state = sim::step(state, inputs, level);
    }
    CHECK(state.ships[1].position.x < at_wall - 5.0f);
}

TEST_CASE("eight ships that fight for the same place never leave the test level") {
    const world::Level level = world::make_test_level();
    const std::vector<glm::vec3> places = world::test_level_lap();
    std::minstd_rand random(1);
    std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
    const auto random_vec3 = [&] {
        const float x = unit(random);
        const float y = unit(random);
        return glm::vec3{x, y, unit(random)};
    };
    float least_depth = 1.0f;
    float worst_overlap = 0.0f;
    for (int fight = 0; fight < 400; ++fight) {
        sim::GameState state;
        // 1.5 times the top speed is the fastest that thrust can make a ship.
        const float top_speed = 1.5f * state.flight.top_speed;
        const glm::vec3 place = places[random() % places.size()];
        for (sim::Ship& ship : state.ships) {
            ship = {.active = true, .position = place + 0.5f * random_vec3(), .velocity = top_speed * random_vec3()};
        }
        sim::ShipInputs inputs{};
        for (int tick = 0; tick < 60; ++tick) {
            for (std::size_t i = 0; i < inputs.size(); ++i) {
                inputs[i] = {.move = glm::sign(place - state.ships[i].position)};
            }
            state = sim::step(state, inputs, level);
            for (const sim::Ship& ship : state.ships) {
                least_depth = std::min(least_depth, world::depth_inside(level, ship.position));
            }
        }
        for (std::size_t a = 0; a < state.ships.size(); ++a) {
            for (std::size_t b = a + 1; b < state.ships.size(); ++b) {
                worst_overlap = std::max(worst_overlap,
                                         kTouching - glm::distance(state.ships[a].position, state.ships[b].position));
            }
        }
    }
    CHECK(least_depth > -0.001f);
    CHECK(worst_overlap < 0.01f);
}
