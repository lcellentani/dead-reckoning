#include "world/collision.h"

#include <doctest/doctest.h>

#include <array>
#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include "world/level_builder.h"

using namespace dr;

namespace {

constexpr world::RoomColors kGrey{.walls = {0.5f, 0.5f, 0.5f}, .obstacles = {0.8f, 0.8f, 0.8f}};

// 20 x 10 x 20 m, with a 4 m wide column in the middle.
world::Level room_with_column() {
    world::Level level;
    const std::array column{world::box_around({}, {4.0f, 10.0f, 4.0f})};
    world::add_room(level.cells, world::box_around({}, {20.0f, 10.0f, 20.0f}), column, {}, kGrey);
    world::connect_portals(level.cells);
    return level;
}

void check_contact(const std::optional<world::Contact>& contact, glm::vec3 normal, float depth) {
    REQUIRE(contact.has_value());
    CHECK(glm::distance(contact->normal, normal) < 1e-4f);
    CHECK(contact->depth == doctest::Approx(depth).epsilon(1e-3));
}

}  // namespace

TEST_CASE("a sphere away from every wall has no contact") {
    CHECK_FALSE(world::deepest_contact(room_with_column(), {6.0f, 0.0f, 6.0f}, 1.0f));
}

TEST_CASE("a sphere against a wall is pushed straight off it") {
    check_contact(world::deepest_contact(room_with_column(), {9.4f, 0.0f, 6.0f}, 1.0f), {-1.0f, 0.0f, 0.0f}, 0.4f);
}

TEST_CASE("a sphere against a column's edge is pushed away from the edge, from the cells on both sides") {
    const glm::vec3 slanted = glm::normalize(glm::vec3{1.0f, 0.0f, 1.0f});
    const glm::vec3 edge{2.0f, 0.0f, 2.0f};
    check_contact(world::deepest_contact(room_with_column(), edge + 0.8f * slanted, 1.0f), slanted, 0.2f);

    // The centre is in the cell beside the column's corner, and the wall it touches is in the next cell.
    const glm::vec3 mostly_x = glm::normalize(glm::vec3{1.0f, 0.0f, 0.2f});
    check_contact(world::deepest_contact(room_with_column(), edge + 0.7f * mostly_x, 1.0f), mostly_x, 0.3f);
}

TEST_CASE("next to a joint between two faces of a flat wall, only the wall's own direction counts") {
    // The column cuts the outer wall at z = 2.
    for (const float z : {1.8f, 1.99f, 2.0f, 2.01f, 2.3f}) {
        CAPTURE(z);
        check_contact(world::deepest_contact(room_with_column(), {9.5f, 0.0f, z}, 1.0f), {-1.0f, 0.0f, 0.0f}, 0.5f);
    }
}

TEST_CASE("in a corner, the wall that is overlapped most comes first") {
    check_contact(world::deepest_contact(room_with_column(), {9.5f, -4.1f, 6.0f}, 1.0f), {-1.0f, 0.0f, 0.0f}, 0.5f);
    check_contact(world::deepest_contact(room_with_column(), {9.1f, -4.5f, 6.0f}, 1.0f), {0.0f, 1.0f, 0.0f}, 0.5f);
}

TEST_CASE("the depth of a point inside the level") {
    const world::Level level = room_with_column();
    CHECK(world::depth_inside(level, {6.0f, 0.0f, 6.0f}) == doctest::Approx(4.0f));
    CHECK(world::depth_inside(level, {11.0f, 0.0f, 6.0f}) == doctest::Approx(-1.0f));
    // On a portal, which is not a wall.
    CHECK(world::depth_inside(level, {6.0f, 0.0f, 2.0f}) == doctest::Approx(0.0f));
}

TEST_CASE("a level without cells is empty space") {
    CHECK_FALSE(world::deepest_contact({}, {1.0f, 2.0f, 3.0f}, 1.0f));
}

TEST_CASE("every cell is found from its middle, and a level without cells has none") {
    const world::Level level = room_with_column();
    for (std::size_t i = 0; i < level.cells.size(); ++i) {
        CHECK(world::cell_at(level, world::middle_of(level.cells[i])) == static_cast<int>(i));
    }
    CHECK(world::cell_at({}, {}) == -1);
}
