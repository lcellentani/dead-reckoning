#pragma once

#include <glm/vec3.hpp>
#include <span>

#include "sim/game_state.h"
#include "sim/input.h"

namespace dr::client {

// The input that keeps a ship flying around the lap, for a client without a player. `lap` is a closed path: its last
// point is its first, and nothing stands on it.
//
// It only looks at where the ship is now, and remembers nothing. So a bump, lag or a new start in the small room cannot
// confuse it. It does not see walls: some 20 m off the lap, the nearest part of it can be behind one, and the ship then
// pushes against that wall. No bump throws a ship that far.
[[nodiscard]] sim::Input fly_lap(const sim::Ship& ship, std::span<const glm::vec3> lap);

}  // namespace dr::client
