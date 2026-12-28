#pragma once

#include <glm/vec3.hpp>

#include "sim/game_state.h"
#include "world/level.h"

namespace dr::sim {

// A ship collides as a sphere, so it can roll next to a wall without catching on it.
inline constexpr float kShipRadius = 1.0f;  // metres

// How much of its speed into a wall a ship gets back.
inline constexpr float kBounce = 0.2f;

// Moves the ship for one tick, off and along every wall it meets. A wall changes the position and the velocity, never
// the orientation, so scraping along one does not spoil the player's aim.
//
// `arriving` is the ship's velocity before this tick's thrust. Only that part bounces. If thrust bounced too, a ship
// held against a wall would buzz.
Ship move_ship(Ship ship, glm::vec3 arriving, const world::Level& level);

}  // namespace dr::sim
