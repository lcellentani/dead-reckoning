#include "sim/wall_hit.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <random>
#include <span>
#include <vector>

#include "one_ship.h"
#include "sim/flight.h"
#include "sim/tick.h"
#include "world/collision.h"
#include "world/level_builder.h"
#include "world/test_level.h"

// The Collision checks of M1 in docs/ROADMAP.md.

using namespace dr;
using test::kForward;
using test::run_ticks;

namespace {

constexpr world::RoomColors kGrey{.walls = {0.5f, 0.5f, 0.5f}, .obstacles = {0.8f, 0.8f, 0.8f}};
constexpr int kOneSecond = sim::kTicksPerSecond;
// How far from the middle of big_room() a ship is when it touches a wall.
constexpr float kAtWall = 30.0f - sim::kShipRadius;

// 60 m in every direction around the origin, so the nearest wall ahead is at z = -30.
world::Level big_room(std::span<const world::Box> obstacles = {}) {
    world::Level level;
    world::add_room(level.cells, world::box_around({}, glm::vec3{60.0f}), obstacles, {}, kGrey);
    world::connect_portals(level.cells);
    return level;
}

sim::GameState ship_at(glm::vec3 position, glm::vec3 velocity = glm::vec3{0.0f}) {
    sim::GameState state = test::one_ship();
    state.ships[0].position = position;
    state.ships[0].velocity = velocity;
    return state;
}

const sim::Ship& ship(const sim::GameState& state) {
    return state.ships[0];
}

// A wedge with its sharp edge along Y at the origin, opening towards +X.
world::Level wedge(float degrees) {
    constexpr float kLength = 40.0f;
    constexpr float kHalfHeight = 20.0f;
    const float half_width = kLength * std::tan(glm::radians(0.5f * degrees));
    const glm::vec3 up{0.0f, kHalfHeight, 0.0f};
    const glm::vec3 tip{0.0f};
    const glm::vec3 left{kLength, 0.0f, -half_width};
    const glm::vec3 right{kLength, 0.0f, half_width};
    const std::vector<std::vector<glm::vec3>> sides{
        {tip - up, left - up, right - up},
        {tip + up, left + up, right + up},
        {tip - up, left - up, left + up, tip + up},
        {left - up, right - up, right + up, left + up},
        {right - up, tip - up, tip + up, right + up},
    };
    const glm::vec3 inside{0.5f * kLength, 0.0f, 0.0f};
    world::Cell cell;
    for (std::vector<glm::vec3> corners : sides) {
        if (world::distance_to_plane(world::make_face(corners, {}), inside) < 0.0f) {
            std::ranges::reverse(corners);
        }
        cell.faces.push_back(world::make_face(corners, {}));
    }
    return {.cells = {cell}};
}

}  // namespace

TEST_CASE("a head-on hit bounces with 20% of the speed") {
    const world::Level level = big_room();
    sim::GameState state = ship_at({0.0f, 0.0f, -kAtWall + 0.2f}, {0.0f, 0.0f, -29.0f});
    state = run_ticks(state, kForward, 1, level);
    CHECK(ship(state).velocity.z == doctest::Approx(5.8f).epsilon(0.02));
    CHECK(ship(state).position.z == doctest::Approx(-kAtWall).epsilon(0.001));
}

TEST_CASE("a slanted hit keeps the speed along the wall") {
    const world::Level level = big_room();
    // No drag, so that the wall is the only thing that changes the velocity.
    sim::GameState state = ship_at({0.0f, 0.0f, -kAtWall + 0.1f}, {15.0f, 3.0f, -10.0f});
    state.flight.drag = 0.0f;
    state = run_ticks(state, {}, 1, level);
    CHECK(ship(state).velocity.x == doctest::Approx(15.0f).epsilon(0.001));
    CHECK(ship(state).velocity.y == doctest::Approx(3.0f).epsilon(0.001));
    CHECK(ship(state).velocity.z == doctest::Approx(2.0f).epsilon(0.001));
}

TEST_CASE("a ship held against a wall comes to rest") {
    const world::Level level = big_room();
    // After the bounces of a hit at full speed have died out.
    sim::GameState state = run_ticks(ship_at({0.0f, 0.0f, -20.0f}), kForward, 3 * kOneSecond, level);
    for (int tick = 0; tick < kOneSecond; ++tick) {
        const glm::vec3 before = ship(state).position;
        state = run_ticks(state, kForward, 1, level);
        CHECK(glm::distance(ship(state).position, before) < 0.001f);
    }
    // Starting at the wall, one second is enough.
    state = run_ticks(ship_at({0.0f, 0.0f, -kAtWall + 0.1f}), kForward, kOneSecond, level);
    const glm::vec3 before = ship(state).position;
    CHECK(glm::distance(ship(run_ticks(state, kForward, 1, level)).position, before) < 0.001f);
}

TEST_CASE("a ship held against a wall still strafes at full speed") {
    const world::Level level = big_room();
    const sim::GameState state =
        run_ticks(ship_at({-kAtWall + 1.0f, 0.0f, -kAtWall}), {.move = {1.0f, 0.0f, -1.0f}}, 2 * kOneSecond, level);
    CHECK(ship(state).velocity.x > 0.95f * sim::kSidewaysSpeed * sim::Flight{}.top_speed);
}

TEST_CASE("joints in a flat wall and portals do not change the path") {
    // The object cuts the room, so that its walls have several faces and its middle has portals.
    const std::array object{world::box_around({20.0f, 20.0f, 0.0f}, {3.0f, 5.0f, 7.0f})};
    const world::Level cut = big_room(object);
    const world::Level whole = big_room();
    REQUIRE(cut.cells.size() == 26);

    struct Flight {
        glm::vec3 start;
        glm::vec3 move;
    };

    const Flight flights[] = {
        // Along the wall at -X, pressed against it, across its joints.
        {{-kAtWall + 0.5f, -5.0f, 25.0f}, {-1.0f, 0.3f, -1.0f}},
        // The same into the edge between the wall and the floor.
        {{-kAtWall + 0.5f, -kAtWall + 0.5f, 25.0f}, {-1.0f, -1.0f, -1.0f}},
        // Through the middle of the room and its portals.
        {{3.0f, 25.0f, 20.0f}, {-0.2f, -1.0f, -1.0f}},
    };
    for (const Flight& flight : flights) {
        sim::GameState in_cut = ship_at(flight.start);
        sim::GameState in_whole = in_cut;
        float worst = 0.0f;
        for (int tick = 0; tick < 2 * kOneSecond; ++tick) {
            in_cut = run_ticks(in_cut, {.move = flight.move}, 1, cut);
            in_whole = run_ticks(in_whole, {.move = flight.move}, 1, whole);
            worst = std::max(worst, glm::distance(ship(in_cut).position, ship(in_whole).position));
        }
        CHECK(worst < 0.001f);
        CHECK(glm::distance(ship(in_whole).position, flight.start) > 15.0f);
    }
}

TEST_CASE("a ship that clips the edge of a doorway is pushed into the opening") {
    // A doorway 8 m wide in the wall ahead, with a tunnel behind it.
    const world::Quad near_end{
        {{-4.0f, -4.0f, -30.0f}, {4.0f, -4.0f, -30.0f}, {4.0f, 4.0f, -30.0f}, {-4.0f, 4.0f, -30.0f}}};
    world::Quad far_end = near_end;
    for (glm::vec3& corner : far_end) {
        corner.z -= 100.0f;
    }
    world::Level level;
    const world::Box room = world::box_around({}, glm::vec3{60.0f});
    world::add_room(level.cells, room, {}, std::array<world::Quad, 1>{near_end}, kGrey);
    world::add_tunnel(level.cells, std::array{near_end, far_end}, {});
    world::add_room(level.cells, world::box_around({0.0f, 0.0f, -160.0f}, glm::vec3{60.0f}), {},
                    std::array<world::Quad, 1>{far_end}, kGrey);
    world::connect_portals(level.cells);

    // How far the centre is inside the opening, in radii.
    for (const float inside : {0.05f, 0.3f, 0.6f, 0.95f}) {
        for (const glm::vec2 side : {glm::vec2{1.0f, 0.0f}, glm::vec2{0.0f, -1.0f}, glm::vec2{1.0f, 1.0f}}) {
            CAPTURE(inside);
            const glm::vec2 across = (4.0f - inside * sim::kShipRadius) * side;
            sim::GameState state = ship_at({across.x, across.y, -10.0f});
            state = run_ticks(state, kForward, 3 * kOneSecond, level);
            CHECK(ship(state).position.z < -40.0f);
            CHECK(ship(state).velocity.z < -24.0f);
        }
    }
}

TEST_CASE("a column's edge pushes the ship aside") {
    const std::array column{world::box_around({}, {4.0f, 60.0f, 4.0f})};
    const world::Level level = big_room(column);
    // How far the centre is beside the column, in radii.
    for (const float outside : {0.05f, 0.5f, 0.95f}) {
        CAPTURE(outside);
        const float beside = 2.0f + outside * sim::kShipRadius;
        const sim::GameState state = run_ticks(ship_at({beside, 0.0f, 20.0f}), kForward, 3 * kOneSecond, level);
        CHECK(ship(state).position.z < -20.0f);
    }
}

TEST_CASE("a collision never turns the ship") {
    const world::Level level = big_room();
    sim::GameState state = ship_at({0.0f, 0.0f, -25.0f}, {10.0f, 5.0f, -25.0f});
    const glm::quat before = ship(state).orientation;
    state = run_ticks(state, {.move = {1.0f, 0.2f, -1.0f}}, 5 * kOneSecond, level);
    CHECK(ship(state).orientation == before);
}

TEST_CASE("pushed into a corner of 30 degrees, a ship stays inside, gains no speed and comes to rest") {
    const world::Level level = wedge(30.0f);
    sim::GameState state = ship_at({30.0f, 0.0f, 0.5f});
    const sim::Input into_corner{.move = {-1.0f, 0.0f, 0.0f}};
    for (int tick = 0; tick < 5 * kOneSecond; ++tick) {
        state = run_ticks(state, into_corner, 1, level);
        CHECK(world::depth_inside(level, ship(state).position) > 0.95f * sim::kShipRadius);
        CHECK(glm::length(ship(state).velocity) <= sim::kSidewaysSpeed * sim::Flight{}.top_speed + 0.001f);
    }
    const glm::vec3 before = ship(state).position;
    CHECK(glm::distance(ship(run_ticks(state, into_corner, 1, level)).position, before) < 0.001f);
    // It got as far as a sphere can.
    CHECK(before.x == doctest::Approx(sim::kShipRadius / std::sin(glm::radians(15.0f))).epsilon(0.02));
}

TEST_CASE("10,000 random flights at twice the highest speed never leave the test level") {
    const world::Level level = world::make_test_level();
    const std::vector<glm::vec3> starts = world::test_level_lap();
    std::minstd_rand random(1);
    std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
    const auto random_vec3 = [&] {
        const float x = unit(random);
        const float y = unit(random);
        return glm::vec3{x, y, unit(random)};
    };
    float least_depth = 1.0f;
    float worst_overlap = 0.0f;
    for (int flight = 0; flight < 10'000; ++flight) {
        sim::GameState state = ship_at(starts[random() % starts.size()]);
        state.flight.top_speed *= 2.0f;
        // Every axis at full thrust gives 1.5 times the top speed.
        state.ships[0].velocity =
            1.5f * state.flight.top_speed * glm::normalize(random_vec3() + glm::vec3{0.0f, 1e-3f, 0.0f});
        sim::Input input;
        for (int tick = 0; tick < 48; ++tick) {
            if (tick % 12 == 0) {
                input = {.move = glm::sign(random_vec3()), .turn = 5.0f * random_vec3()};
            }
            state = run_ticks(state, input, 1, level);
            least_depth = std::min(least_depth, world::depth_inside(level, ship(state).position));
        }
        const auto contact = world::deepest_contact(level, ship(state).position, sim::kShipRadius);
        worst_overlap = std::max(worst_overlap, contact ? contact->depth : 0.0f);
    }
    // Zero is on a portal, which is still inside.
    CHECK(least_depth > -0.001f);
    CHECK(worst_overlap < 0.05f);
}
