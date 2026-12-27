#pragma once

#include <glm/vec3.hpp>
#include <vector>

namespace dr::world {

// One flat, convex wall of a cell.
struct Face {
    // Counter-clockwise when seen from inside the cell.
    std::vector<glm::vec3> corners;
    // Linear RGB, 0..1.
    glm::vec3 color;
};

// Points into the cell.
glm::vec3 face_normal(const Face& face);

// A convex room or tunnel piece. Convex means that from any point inside, every face is visible.
struct Cell {
    std::vector<Face> faces;
};

struct Level {
    std::vector<Cell> cells;
    glm::vec3 spawn_position;
    glm::vec3 light_position;
};

}  // namespace dr::world
