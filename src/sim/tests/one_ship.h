#pragma once

#include "sim/spawn.h"
#include "sim/step.h"
#include "world/level.h"

namespace dr::test {

// Ship 0 at the level's first spawn spot, at rest.
inline sim::GameState one_ship(const world::Level& level = {}) {
    sim::GameState state;
    sim::spawn_ship(state, level);
    return state;
}

// The same input for ship 0 on every tick. Without a level, the ship flies in empty space.
inline sim::GameState run_ticks(sim::GameState state, const sim::Input& input, int ticks,
                                const world::Level& level = {}) {
    sim::ShipInputs inputs{};
    inputs[0] = input;
    for (int i = 0; i < ticks; ++i) {
        state = sim::step(state, inputs, level);
    }
    return state;
}

inline const sim::Input kForward{.move = {0.0f, 0.0f, -1.0f}};

}  // namespace dr::test
