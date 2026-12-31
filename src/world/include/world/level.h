#pragma once

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <vector>

namespace dr::world {

// The value of Face::portal_to for a solid wall.
inline constexpr int kWall = -1;

// One flat, convex side of a cell. Build it with make_face().
struct Face {
    // Counter-clockwise when seen from inside the cell.
    std::vector<glm::vec3> corners;
    // Linear RGB, 0..1. Not used for a portal.
    glm::vec3 color{0.0f};
    // Unit length, pointing into the cell. Follows from the corners, but is needed too often to work out each time.
    glm::vec3 normal{0.0f};
    // The index of the cell on the other side, or kWall. That cell has a face with the same corners in reverse order.
    int portal_to = kWall;
};

Face make_face(std::vector<glm::vec3> corners, glm::vec3 color);

// How far the point is in front of the face's plane. Negative is behind it, outside the cell.
float distance_to_plane(const Face& face, glm::vec3 point);

// A convex room or tunnel piece. Convex means that from any point inside, every face is visible.
struct Cell {
    std::vector<Face> faces;
};

// A point inside the cell, near its middle.
glm::vec3 middle_of(const Cell& cell);

// Where a player can start.
struct SpawnSpot {
    glm::vec3 position{0.0f};
    // From the ship's space to world space. Unit length.
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
};

struct Level {
    std::vector<Cell> cells;
    // At least one. A level that names none starts everyone at the origin, which is enough for empty space.
    std::vector<SpawnSpot> spawn_spots{SpawnSpot{}};
};

}  // namespace dr::world
