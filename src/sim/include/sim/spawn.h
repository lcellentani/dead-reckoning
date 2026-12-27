#pragma once

#include <optional>

#include "sim/game_state.h"
#include "world/level.h"

namespace dr::sim {

// Puts a new ship at the level's spawn point and returns its index, or nothing if all kMaxShips slots are taken.
std::optional<int> spawn_ship(GameState& state, const world::Level& level);

}  // namespace dr::sim
