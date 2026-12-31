#pragma once

#include <optional>

#include "sim/game_state.h"
#include "world/level.h"

namespace dr::sim {

// Puts a new ship at rest at the spawn spot that has the most room around it, and returns its index. Returns nothing if
// all kMaxShips slots are taken.
std::optional<int> spawn_ship(GameState& state, const world::Level& level);

// Frees the slot. The next ship to spawn may get it.
void remove_ship(GameState& state, int ship);

}  // namespace dr::sim
