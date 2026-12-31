#include "world/test_level.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <functional>
#include <stdexcept>

#include "level_checks.h"

using namespace dr;

namespace {

// The same as in `sim`, which this module does not know.
constexpr float kShipRadius = 1.5f;

// Flies nowhere: it only walks along the lap and measures the room there is.
void check_lap_is_clear(const world::TestLevelSizes& sizes) {
    const world::Level level = world::make_test_level(sizes);
    const std::vector<glm::vec3> lap = world::test_level_lap(sizes);
    int blocked = 0;
    for (std::size_t i = 0; i + 1 < lap.size(); ++i) {
        for (int step = 0; step <= 100; ++step) {
            const glm::vec3 point = glm::mix(lap[i], lap[i + 1], static_cast<float>(step) / 100.0f);
            blocked += world::depth_inside(level, point) < -1e-3f || world::deepest_contact(level, point, kShipRadius);
        }
    }
    CHECK(blocked == 0);
    CHECK(lap.front() == lap.back());
}

}  // namespace

TEST_CASE("the test level is closed, and a ship fits through a whole lap") {
    const world::Level level = world::make_test_level();
    test::check_level_is_closed(level);
    check_lap_is_clear({});
}

TEST_CASE("eight players can start in the small room, clear of the walls, apart, and in sight of each other") {
    const world::Level level = world::make_test_level();
    REQUIRE(level.spawn_spots.size() == 8);
    const int small_room = world::cell_at(level, {});
    for (const world::SpawnSpot& spot : level.spawn_spots) {
        // A cell is convex, so nothing stands between two points in the same one.
        CHECK(world::cell_at(level, spot.position) == small_room);
        CHECK(world::depth_inside(level, spot.position) > 2.0f);

        const glm::vec3 nose = spot.orientation * glm::vec3{0.0f, 0.0f, -1.0f};
        const glm::vec3 to_middle{-spot.position.x, 0.0f, -spot.position.z};
        CHECK(glm::dot(nose, glm::normalize(to_middle)) > 0.999f);

        for (const world::SpawnSpot& other : level.spawn_spots) {
            CHECK((&spot == &other || glm::distance(spot.position, other.position) > 6.0f));
        }
    }
}

TEST_CASE("changing any size still gives a closed level") {
    using Sizes = world::TestLevelSizes;
    const std::function<void(Sizes&)> changes[] = {
        [](Sizes& s) { s.small_room = {20.0f, 15.0f, 13.0f}; },
        [](Sizes& s) { s.straight_tunnel_width = 5.5f; },
        [](Sizes& s) { s.medium_arena = {40.0f, 25.0f, 36.0f}; },
        [](Sizes& s) { s.column_width = 4.3f; },
        [](Sizes& s) { s.column_offset = 12.0f; },
        [](Sizes& s) { s.curved_tunnel_width = 7.7f; },
        [](Sizes& s) { s.curve_radius = 41.0f; },
        [](Sizes& s) { s.curve_pieces = 13; },
        [](Sizes& s) { s.large_arena = {70.0f, 50.0f, 44.0f}; },
        [](Sizes& s) { s.big_object_width = 21.0f; },
        [](Sizes& s) { s.shaft_width = 6.0f; },
        [](Sizes& s) { s.shaft_length = 33.0f; },
        [](Sizes& s) { s.tall_room = {18.0f, 50.0f, 30.0f}; },
        [](Sizes& s) { s.corner_tunnel_width = 8.1f; },
        [](Sizes& s) { s.corner_tunnel_height = 17.0f; },
    };
    // Counts from 1, to say which line above failed.
    int index = 0;
    for (const auto& change : changes) {
        ++index;
        CAPTURE(index);
        Sizes sizes;
        change(sizes);
        test::check_level_is_closed(world::make_test_level(sizes));
        check_lap_is_clear(sizes);
    }
}

TEST_CASE("a size that cannot work is refused") {
    CHECK_THROWS_AS(world::make_test_level({.straight_tunnel_width = 14.0f}), std::invalid_argument);
}
