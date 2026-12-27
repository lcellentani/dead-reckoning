#include "world/test_room.h"

#include <array>
#include <cstddef>

namespace dr::world {

namespace {

struct Wall {
    // Floor corner where the wall starts. It ends where the next wall starts.
    float x;
    float z;
    glm::vec3 color;
};

// Counter-clockwise seen from above, which is what makes the faces built below point inwards.
constexpr std::array<Wall, 5> kWalls{{
    {-6.0f, 8.0f, {0.60f, 0.35f, 0.70f}},   // behind the spawn, violet
    {5.0f, 10.0f, {0.75f, 0.20f, 0.15f}},   // right, red
    {8.0f, -2.0f, {0.80f, 0.60f, 0.10f}},   // ahead on the right, yellow
    {2.0f, -10.0f, {0.15f, 0.55f, 0.25f}},  // ahead on the left, green
    {-7.0f, -6.0f, {0.15f, 0.35f, 0.75f}},  // left, blue
}};

glm::vec3 floor_corner(const Wall& wall) {
    return {wall.x, 0.0f, wall.z};
}

glm::vec3 ceiling_corner(const Wall& wall) {
    // The ceiling is one sloping plane, so it stays flat and the cell stays convex.
    return {wall.x, 5.0f + 0.15f * wall.x - 0.1f * wall.z, wall.z};
}

}  // namespace

Level make_test_room() {
    Face floor{.corners = {}, .color = {0.35f, 0.35f, 0.35f}};
    Face ceiling{.corners = {}, .color = {0.20f, 0.60f, 0.65f}};
    Cell room;

    for (std::size_t i = 0; i < kWalls.size(); ++i) {
        const Wall& wall = kWalls[i];
        const Wall& next = kWalls[(i + 1) % kWalls.size()];
        room.faces.push_back(
            {.corners = {floor_corner(next), floor_corner(wall), ceiling_corner(wall), ceiling_corner(next)},
             .color = wall.color});
        floor.corners.push_back(floor_corner(wall));
        // Seen from below, the same order runs clockwise, so the ceiling takes the corners in reverse.
        ceiling.corners.insert(ceiling.corners.begin(), ceiling_corner(wall));
    }
    room.faces.push_back(floor);
    room.faces.push_back(ceiling);

    return {.cells = {room}, .spawn_position = {0.0f, 2.0f, 4.0f}, .light_position = {4.0f, 4.0f, -3.0f}};
}

}  // namespace dr::world
