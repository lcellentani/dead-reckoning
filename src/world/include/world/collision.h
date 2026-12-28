#pragma once

#include <glm/vec3.hpp>
#include <optional>

#include "world/level.h"

namespace dr::world {

// Where a sphere overlaps a wall.
struct Contact {
    // Unit length, from the wall towards the middle of the sphere. Moving the sphere by normal * depth frees it.
    glm::vec3 normal;
    float depth;  // metres
};

// The wall that the sphere overlaps most, or nothing if it touches none.
//
// Only that one, because freeing the sphere from it often frees it from the others too. On a flat wall made of several
// faces, the neighbouring faces' edges also overlap the sphere, at a slant. Using those would make the ship bump over
// joints that nobody can see.
//
// Only looks in the cell that holds the centre, and in those the sphere reaches into through portals. The centre must
// be inside the level. A level without cells is empty space.
std::optional<Contact> deepest_contact(const Level& level, glm::vec3 center, float radius);

// The index of the cell the point is in, or -1 if the level has no cells. For a point outside every cell, the one it is
// least far outside of.
int cell_at(const Level& level, glm::vec3 point);

// How far inside the level the point is: the distance to the nearest side of the cell it is in, portals included.
// Negative if it is outside every cell.
float depth_inside(const Level& level, glm::vec3 point);

}  // namespace dr::world
