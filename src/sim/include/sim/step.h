#pragma once

#include <array>

#include "sim/game_state.h"
#include "sim/input.h"
#include "world/level.h"

namespace dr::sim {

// Indexed by ship. Entries for inactive ships are ignored.
using ShipInputs = std::array<Input, kMaxShips>;

// The state one tick later. Depends on nothing but its arguments.
[[nodiscard]] GameState step(const GameState& state, const ShipInputs& inputs, const world::Level& level);

}  // namespace dr::sim
