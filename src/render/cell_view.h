#pragma once

#include <glm/vec3.hpp>
#include <vector>

#include "surface_mesh.h"
#include "world/level.h"

// The cell view shows how the level is cut into cells. It is for whoever builds levels or reads the code, not for play.

namespace dr::render {

// One colour per cell. Cells joined by a portal never have the same one.
std::vector<glm::vec3> pick_cell_colors(const world::Level& level);

// Drawn instead of the level's own mesh. The walls have the colour of their cell, and every portal has a bright frame.
std::vector<SurfaceVertex> make_cell_view_mesh(const world::Level& level);

}  // namespace dr::render
