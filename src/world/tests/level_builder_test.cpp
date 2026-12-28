#include "world/level_builder.h"

#include <doctest/doctest.h>

#include <array>
#include <stdexcept>

#include "level_checks.h"

using namespace dr;

namespace {

constexpr world::RoomColors kGrey{.walls = {0.5f, 0.5f, 0.5f}, .obstacles = {0.8f, 0.8f, 0.8f}};
const world::Box kRoom = world::box_around({}, {20.0f, 10.0f, 20.0f});

world::Quad opening_in_far_wall(float x, float width) {
    const float h = 0.5f * width;
    return {{{x - h, -h, -10.0f}, {x + h, -h, -10.0f}, {x + h, h, -10.0f}, {x - h, h, -10.0f}}};
}

}  // namespace

TEST_CASE("a room without obstacles or openings is one closed cell") {
    world::Level level;
    world::add_room(level.cells, kRoom, {}, {}, kGrey);
    world::connect_portals(level.cells);
    CHECK(level.cells.size() == 1);
    test::check_level_is_closed(level);
}

TEST_CASE("a column from floor to ceiling leaves eight cells around it") {
    world::Level level;
    const std::array column{world::box_around({}, {2.0f, 10.0f, 2.0f})};
    world::add_room(level.cells, kRoom, column, {}, kGrey);
    world::connect_portals(level.cells);
    CHECK(level.cells.size() == 8);
    CHECK(world::depth_inside(level, {}) < -0.9f);
    test::check_level_is_closed(level);
}

TEST_CASE("an object in mid-air leaves 26 cells around it") {
    world::Level level;
    const std::array object{world::box_around({1.0f, 0.5f, -2.0f}, {4.0f, 3.0f, 5.0f})};
    world::add_room(level.cells, kRoom, object, {}, kGrey);
    world::connect_portals(level.cells);
    CHECK(level.cells.size() == 26);
    test::check_level_is_closed(level);
}

TEST_CASE("a tunnel joins two rooms through openings in their walls") {
    world::Level level;
    // Off centre, so that matching the opening's corners to the wall's is not trivial.
    const world::Quad near_end = opening_in_far_wall(4.0f, 6.0f);
    world::Quad far_end = near_end;
    for (glm::vec3& corner : far_end) {
        corner.z -= 15.0f;
    }
    world::add_room(level.cells, kRoom, {}, std::array<world::Quad, 1>{near_end}, kGrey);
    world::add_tunnel(level.cells, std::array{near_end, far_end}, {});
    world::add_room(level.cells, world::box_around({0.0f, 0.0f, -35.0f}, {20.0f, 10.0f, 20.0f}), {},
                    std::array<world::Quad, 1>{far_end}, kGrey);
    world::connect_portals(level.cells);
    CHECK(level.cells.size() == 3);
    test::check_level_is_closed(level);
}

TEST_CASE("impossible levels are refused") {
    std::vector<world::Cell> cells;
    // Wider than the wall.
    CHECK_THROWS_AS(
        world::add_room(cells, kRoom, {}, std::array<world::Quad, 1>{opening_in_far_wall(0.0f, 12.0f)}, kGrey),
        std::invalid_argument);
    // Where an obstacle cuts the wall in two.
    const std::array column{world::box_around({}, {2.0f, 10.0f, 2.0f})};
    CHECK_THROWS_AS(
        world::add_room(cells, kRoom, column, std::array<world::Quad, 1>{opening_in_far_wall(0.0f, 6.0f)}, kGrey),
        std::invalid_argument);
    // Two in one wall. The message matters: both openings are fine by themselves, so nothing else gives a hint.
    const std::array two{opening_in_far_wall(-5.0f, 4.0f), opening_in_far_wall(5.0f, 4.0f)};
    CHECK_THROWS_WITH_AS(world::add_room(cells, kRoom, {}, two, kGrey),
                         "add_room: two openings are in the same wall of one cell", std::invalid_argument);
    // An obstacle between them cuts that wall, and then each has its own.
    CHECK_NOTHROW(world::add_room(cells, kRoom, column, two, kGrey));
    // An opening with nothing behind it.
    cells.clear();
    world::add_room(cells, kRoom, {}, std::array<world::Quad, 1>{opening_in_far_wall(0.0f, 6.0f)}, kGrey);
    CHECK_THROWS_AS(world::connect_portals(cells), std::invalid_argument);
}
