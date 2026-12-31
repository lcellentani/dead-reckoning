#include "sim/spawn.h"

#include <doctest/doctest.h>

#include <glm/geometric.hpp>
#include <random>

#include "sim/wall_hit.h"
#include "world/test_level.h"

using namespace dr;

TEST_CASE("spawning stops when every slot is taken, and a removed ship's slot is used again") {
    sim::GameState state;
    for (int i = 0; i < sim::kMaxShips; ++i) {
        CHECK(sim::spawn_ship(state, world::Level{}) == i);
    }
    CHECK_FALSE(sim::spawn_ship(state, world::Level{}).has_value());

    sim::remove_ship(state, 3);
    CHECK_FALSE(state.ships[3].active);
    CHECK(sim::spawn_ship(state, world::Level{}) == 3);
}

TEST_CASE("the second player starts opposite the first, and can see them") {
    const world::Level level = world::make_test_level();
    sim::GameState state;
    sim::spawn_ship(state, level);
    sim::spawn_ship(state, level);
    for (const int own : {0, 1}) {
        const sim::Ship& ship = state.ships.at(static_cast<std::size_t>(own));
        const sim::Ship& other = state.ships.at(static_cast<std::size_t>(1 - own));
        const glm::vec3 seen = glm::inverse(ship.orientation) * (other.position - ship.position);
        // The camera sees 30 degrees up and down.
        CHECK(seen.z < 0.0f);
        CHECK(std::abs(seen.x / seen.z) < 0.01f);
        CHECK(std::abs(seen.y / seen.z) < 0.5f);
    }
}

TEST_CASE("nobody starts inside another ship, wherever the seven others are in the small room") {
    const world::Level level = world::make_test_level();
    std::mt19937 random(1);
    const auto coordinate = [&random](float size) {
        return size * (static_cast<float>(random() % 1000) / 1000.0f - 0.5f);
    };
    const glm::vec3 room = world::TestLevelSizes{}.small_room;
    for (int game = 0; game < 10'000; ++game) {
        sim::GameState state;
        for (std::size_t i = 0; i < 7; ++i) {
            state.ships.at(i) = {.active = true,
                                 .position = {coordinate(room.x), coordinate(room.y), coordinate(room.z)}};
        }
        REQUIRE(sim::spawn_ship(state, level) == 7);
        for (std::size_t i = 0; i < 7; ++i) {
            REQUIRE(glm::distance(state.ships.at(i).position, state.ships[7].position) > 2.0f * sim::kShipRadius);
        }
    }
}
