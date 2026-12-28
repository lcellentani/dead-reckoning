#pragma once

#include "sim/game_state.h"
#include "sim/input.h"

// How a ship answers its controls. Walls are not known here: see wall_hit.h.
namespace dr::sim {

// Fractions of Flight::top_speed, which is the speed straight ahead. Reverse is weak so that nobody backs through a
// whole level. Sideways and up and down are strong, because dodging depends on them.
inline constexpr float kReverseSpeed = 0.65f;
inline constexpr float kSidewaysSpeed = 0.8f;

// rad/s, around each axis. Far beyond what a hand asks for: it only stops a broken or cheating client.
inline constexpr float kMaxTurnSpeed = 20.5f;

// Turns the ship around its own axes, then levels it if the input asks for that.
[[nodiscard]] Ship turn_ship(Ship ship, const Input& input);

// One tick of thrust against drag. Changes the velocity only.
[[nodiscard]] Ship thrust_ship(Ship ship, const Input& input, const Flight& flight);

}  // namespace dr::sim
