#pragma once

#include <array>

#include "sim/game_state.h"
#include "world/level.h"

namespace dr::sim {

// How much of the speed at which two ships meet they get back when they part. All ships weigh the same, so one that
// hits a resting ship head-on keeps about a sixth of its speed, and the other takes the rest.
inline constexpr float kBumpBounce = 0.65f;

// Pushes apart the ships that overlap, and off the walls behind them. Call once per tick, after every ship has moved.
// Like a wall, a bump never turns a ship.
[[nodiscard]] std::array<Ship, kMaxShips> bump_ships(std::array<Ship, kMaxShips> ships, const world::Level& level);

}  // namespace dr::sim
