#pragma once

#include <glm/vec3.hpp>
#include <vector>

#include "world/level.h"

namespace dr::world {

// Every size in the test level, in metres. Change them here. Rooms are width (X), height (Y), depth (Z); tunnels are
// square. The rest of the level moves to fit. An impossible combination, such as a tunnel wider than its room, throws
// std::invalid_argument when the level is built.
struct TestLevelSizes {
    glm::vec3 small_room{16.0f, 12.0f, 16.0f};
    float straight_tunnel_width = 8.0f;
    glm::vec3 medium_arena{36.0f, 20.0f, 36.0f};
    float column_width = 3.0f;
    // From the middle of the arena to the middle of each of its four columns, along X and along Z.
    // This leaves 8 m to the walls, as wide as the straight tunnel. With 4.5 m, Ludo could not fly around one.
    float column_offset = 8.5f;
    float curved_tunnel_width = 12.0f;
    // To the middle of the tunnel. It also decides how long the straight tunnel is.
    float curve_radius = 30.0f;
    int curve_pieces = 8;
    glm::vec3 large_arena{56.0f, 40.0f, 56.0f};
    float big_object_width = 16.0f;
    float shaft_width = 10.0f;
    float shaft_length = 16.0f;
    glm::vec3 tall_room{24.0f, 32.0f, 24.0f};
    float corner_tunnel_width = 10.0f;
    // From the tall room's floor to the middle of the tunnel that leaves it.
    float corner_tunnel_height = 10.0f;
};

// The level for finding out which sizes and shapes are good to fly in. A loop, in this order:
//
//   small room -> straight tunnel -> medium arena with four columns -> curved tunnel -> large arena with one big object
//   -> shaft down -> tall room -> tunnel with a sharp corner, which turns straight up -> the small room's floor
//
// Seen from above. The tall room is under the large arena. The last tunnel leaves it towards -X and comes up under
// the small room.
//
//       medium ===.
//         |        \           -Z
//         |         |           |
//       small     large        +-- +X
//
// Players start in the small room. It has a spot in each of its eight corners, and all of them look towards the middle.
Level make_test_level(const TestLevelSizes& sizes = {});

// Points along one lap, starting and ending in the small room. The straight line from each to the next is clear.
std::vector<glm::vec3> test_level_lap(const TestLevelSizes& sizes = {});

}  // namespace dr::world
