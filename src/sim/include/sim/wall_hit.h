#pragma once

#include "sim/game_state.h"
#include "world/level.h"

namespace dr::sim {

// A ship collides as a sphere, so it can roll next to a wall without catching on it. It is drawn a little larger.
inline constexpr float kShipRadius = 1.5f;  // metres

// The furthest a ship may be moved before it is pushed out of the walls again. Because it is less than the radius, the
// centre can never get past a wall in one go, however fast the ship is.
inline constexpr float kMaxStep = 0.5f * kShipRadius;

// How much of its speed into a wall a ship gets back.
inline constexpr float kWallBounce = 0.2f;

// Moves the ship for one tick, off and along every wall it meets. A wall changes the position and the velocity, never
// the orientation, so scraping along one does not spoil the player's aim.
[[nodiscard]] Ship move_ship(Ship ship, const world::Level& level);

// Moves the ship off every wall it overlaps, and turns its speed around where that went into the wall. The ship must
// have been clear of the walls no more than kMaxStep ago.
[[nodiscard]] Ship push_out_of_walls(Ship ship, const world::Level& level);

}  // namespace dr::sim
