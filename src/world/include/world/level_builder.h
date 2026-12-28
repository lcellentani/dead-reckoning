#pragma once

#include <array>
#include <glm/vec3.hpp>
#include <span>
#include <vector>

#include "world/level.h"

// Builds the cells of a level from rooms and tunnels.
//
// First add every room and tunnel, then call connect_portals() once. A tunnel's end and the opening it leads to must
// have the same corners. All corners are rounded to 1/1024 m, so they then meet exactly, without a crack.
namespace dr::world {

// Four corners in order around a flat rectangle or trapezium, in either direction.
using Quad = std::array<glm::vec3, 4>;

// A box along the world's axes.
struct Box {
    glm::vec3 min;
    glm::vec3 max;
};

Box box_around(glm::vec3 center, glm::vec3 size);

struct RoomColors {
    glm::vec3 walls;
    glm::vec3 obstacles;
};

// A box-shaped room.
//
// A cell must be convex, so it cannot have an obstacle in the middle. Instead, the room is cut into smaller boxes along
// the sides of every obstacle, the boxes inside an obstacle are left out, and the rest are joined by portals.
//
// Each opening lies in one of the room's walls. It may fill a wall, but it must not cross one of those cuts, and two
// openings in the same wall need a cut between them. Throws std::invalid_argument if the openings break these rules.
void add_room(std::vector<Cell>& cells, const Box& room, std::span<const Box> obstacles, std::span<const Quad> openings,
              const RoomColors& colors);

// A tunnel through the rings, in order, open at both ends. Each pair of rings becomes one cell, so a curve is made of
// short straight pieces. Corner i of one ring is joined to corner i of the next.
void add_tunnel(std::vector<Cell>& cells, std::span<const Quad> rings, glm::vec3 color);

// Finds the cell behind every portal. Throws std::invalid_argument if a portal leads nowhere.
void connect_portals(std::vector<Cell>& cells);

}  // namespace dr::world
