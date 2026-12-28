#include "sim/step.h"

#include <doctest/doctest.h>

#include "one_ship.h"

using namespace dr;

TEST_CASE("a step counts one tick and moves only active ships") {
    sim::ShipInputs inputs{};
    inputs.fill(test::kForward);
    const sim::GameState state = sim::step(test::one_ship(), inputs, {});
    CHECK(state.tick == 1);
    CHECK(state.ships[0].position.z < 0.0f);
    CHECK(state.ships[1] == sim::Ship{});
}

TEST_CASE("spawning stops when every slot is taken") {
    sim::GameState state;
    for (int i = 0; i < sim::kMaxShips; ++i) {
        CHECK(sim::spawn_ship(state, world::Level{}) == i);
    }
    CHECK_FALSE(sim::spawn_ship(state, world::Level{}).has_value());
}
