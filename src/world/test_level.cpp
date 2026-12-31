#include "world/test_level.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <vector>

#include "world/level_builder.h"

namespace dr::world {

namespace {

constexpr glm::vec3 kX{1.0f, 0.0f, 0.0f};
constexpr glm::vec3 kY{0.0f, 1.0f, 0.0f};
constexpr glm::vec3 kZ{0.0f, 0.0f, 1.0f};

// About how long each piece of a straight tunnel is.
constexpr float kPieceLength = 8.0f;

// Where everything is. The small room is at the origin and the rest follows from the sizes.
struct Layout {
    glm::vec3 medium;
    glm::vec3 large;
    glm::vec3 tall;
    // The curve starts in the medium arena's +X wall and ends in the large arena's -Z wall.
    glm::vec3 curve_center;
    // Where the last tunnel turns up.
    glm::vec3 corner;
};

Layout lay_out(const TestLevelSizes& s) {
    Layout layout{};
    // The curve moves as far along X as along Z: one radius.
    layout.large = {0.5f * s.medium_arena.x + s.curve_radius, 0.0f, 0.0f};
    layout.medium = {0.0f, 0.0f, -0.5f * s.large_arena.z - s.curve_radius};
    layout.curve_center = {0.5f * s.medium_arena.x, 0.0f, -0.5f * s.large_arena.z};
    layout.tall = layout.large - kY * (0.5f * s.large_arena.y + s.shaft_length + 0.5f * s.tall_room.y);
    layout.corner = {0.0f, layout.tall.y - 0.5f * s.tall_room.y + s.corner_tunnel_height, 0.0f};
    return layout;
}

// A square across a tunnel. `right` and `up` are unit vectors across it.
Quad ring(glm::vec3 center, glm::vec3 right, glm::vec3 up, float width) {
    const glm::vec3 r = 0.5f * width * right;
    const glm::vec3 u = 0.5f * width * up;
    return {center - r - u, center + r - u, center + r + u, center - r + u};
}

std::vector<Quad> straight_rings(glm::vec3 from, glm::vec3 to, glm::vec3 right, glm::vec3 up, float width) {
    const int pieces = std::max(1, static_cast<int>(std::round(glm::distance(from, to) / kPieceLength)));
    std::vector<Quad> rings;
    for (int i = 0; i <= pieces; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(pieces);
        rings.push_back(ring(from + t * (to - from), right, up, width));
    }
    return rings;
}

glm::vec3 point_on_curve(const TestLevelSizes& s, const Layout& layout, float t) {
    const float angle = t * glm::half_pi<float>();
    return layout.curve_center + s.curve_radius * (std::sin(angle) * kX - std::cos(angle) * kZ);
}

std::vector<Quad> curve_rings(const TestLevelSizes& s, const Layout& layout) {
    std::vector<Quad> rings;
    for (int i = 0; i <= s.curve_pieces; ++i) {
        const glm::vec3 point = point_on_curve(s, layout, static_cast<float>(i) / static_cast<float>(s.curve_pieces));
        const glm::vec3 outwards = glm::normalize(point - layout.curve_center);
        rings.push_back(ring(point, outwards, kY, s.curved_tunnel_width));
    }
    return rings;
}

// One in each corner of the room, with the nose level and turned to the middle.
std::vector<SpawnSpot> corner_spots(const glm::vec3& room) {
    // Keeps the hull off the walls, and leaves space to turn around.
    constexpr float kFromWalls = 2.5f;
    const glm::vec3 corner = 0.5f * room - kFromWalls;
    std::vector<SpawnSpot> spots;
    for (const float z : {corner.z, -corner.z}) {
        for (const float y : {-corner.y, corner.y}) {
            for (const float x : {-corner.x, corner.x}) {
                // The nose is -Z before the turn, so without one it looks at the middle from (0, y, +z).
                spots.push_back({.position = {x, y, z}, .orientation = glm::angleAxis(std::atan2(x, z), kY)});
            }
        }
    }
    return spots;
}

}  // namespace

Level make_test_level(const TestLevelSizes& s) {
    const Layout layout = lay_out(s);

    const std::vector<Quad> straight = straight_rings(
        -0.5f * s.small_room.z * kZ, layout.medium + 0.5f * s.medium_arena.z * kZ, kX, kY, s.straight_tunnel_width);
    const std::vector<Quad> curve = curve_rings(s, layout);
    const std::vector<Quad> shaft = straight_rings(layout.large - 0.5f * s.large_arena.y * kY,
                                                   layout.tall + 0.5f * s.tall_room.y * kY, kX, kZ, s.shaft_width);
    // The corner itself is a cube that both legs of the last tunnel open into.
    const float half_corner = 0.5f * s.corner_tunnel_width;
    const glm::vec3 tall_exit{layout.tall.x - 0.5f * s.tall_room.x, layout.corner.y, 0.0f};
    const std::vector<Quad> level_leg =
        straight_rings(tall_exit, layout.corner + half_corner * kX, kZ, kY, s.corner_tunnel_width);
    const std::vector<Quad> rising_leg =
        straight_rings(layout.corner + half_corner * kY, -0.5f * s.small_room.y * kY, kX, kZ, s.corner_tunnel_width);

    std::vector<Box> columns;
    for (const float x : {-s.column_offset, s.column_offset}) {
        for (const float z : {-s.column_offset, s.column_offset}) {
            columns.push_back(
                box_around(layout.medium + glm::vec3{x, 0.0f, z}, {s.column_width, s.medium_arena.y, s.column_width}));
        }
    }
    const Box big_object = box_around(layout.large, glm::vec3{s.big_object_width});

    constexpr RoomColors kViolet{.walls = {0.60f, 0.35f, 0.70f}, .obstacles = {0.0f, 0.0f, 0.0f}};
    constexpr RoomColors kGreen{.walls = {0.25f, 0.60f, 0.35f}, .obstacles = {0.85f, 0.75f, 0.30f}};
    constexpr RoomColors kBlue{.walls = {0.25f, 0.45f, 0.80f}, .obstacles = {0.90f, 0.50f, 0.20f}};
    constexpr RoomColors kRed{.walls = {0.75f, 0.30f, 0.25f}, .obstacles = {0.0f, 0.0f, 0.0f}};
    constexpr glm::vec3 kTunnelColor{0.60f, 0.60f, 0.62f};

    Level level;
    add_room(level.cells, box_around({}, s.small_room), {}, std::array{straight.front(), rising_leg.back()}, kViolet);
    add_tunnel(level.cells, straight, kTunnelColor);
    add_room(level.cells, box_around(layout.medium, s.medium_arena), columns,
             std::array{straight.back(), curve.front()}, kGreen);
    add_tunnel(level.cells, curve, kTunnelColor);
    add_room(level.cells, box_around(layout.large, s.large_arena), std::array{big_object},
             std::array{curve.back(), shaft.front()}, kBlue);
    add_tunnel(level.cells, shaft, kTunnelColor);
    add_room(level.cells, box_around(layout.tall, s.tall_room), {}, std::array{shaft.back(), level_leg.front()}, kRed);
    add_tunnel(level.cells, level_leg, kTunnelColor);
    add_room(level.cells, box_around(layout.corner, glm::vec3{s.corner_tunnel_width}), {},
             std::array{level_leg.back(), rising_leg.front()}, {.walls = kTunnelColor, .obstacles = {}});
    add_tunnel(level.cells, rising_leg, kTunnelColor);
    connect_portals(level.cells);
    level.spawn_spots = corner_spots(s.small_room);
    return level;
}

std::vector<glm::vec3> test_level_lap(const TestLevelSizes& s) {
    const Layout layout = lay_out(s);
    std::vector<glm::vec3> lap{{}, layout.medium};
    for (int i = 0; i <= s.curve_pieces; ++i) {
        lap.push_back(point_on_curve(s, layout, static_cast<float>(i) / static_cast<float>(s.curve_pieces)));
    }
    // Down past the big object on its near side, then under it to the shaft.
    const float below_object = -0.25f * (s.large_arena.y + s.big_object_width);
    const glm::vec3 near_object = layout.large - 0.25f * (s.large_arena.z + s.big_object_width) * kZ;
    lap.push_back(near_object);
    lap.push_back(near_object + below_object * kY);
    lap.push_back(layout.large + below_object * kY);
    lap.push_back({layout.tall.x, layout.corner.y, layout.tall.z});
    lap.push_back(layout.corner);
    lap.emplace_back(0.0f);
    return lap;
}

}  // namespace dr::world
