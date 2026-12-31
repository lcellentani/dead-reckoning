#pragma once

#include <vector>

#include "surface_mesh.h"

namespace dr::render {

// How far any part of the ship is from its middle, at most. The sphere it collides as has a radius of 1.5 m, so up to
// 0.5 m sticks out and can dip into a wall or another ship.
inline constexpr float kShipReach = 2.0f;  // metres

// A stand-in until there is a real ship model: a rough, compact fighter. It is made to be read at a glance: a red nose,
// engines that glow at the back, and a tail fin and a blue canopy on top.
std::vector<SurfaceVertex> make_ship_mesh();

}  // namespace dr::render
