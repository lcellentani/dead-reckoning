#include "ship_mesh.h"

#include <array>
#include <glm/geometric.hpp>

namespace dr::render {

namespace {

constexpr glm::vec3 kHull{0.55f, 0.57f, 0.60f};
constexpr glm::vec3 kWing{0.42f, 0.45f, 0.50f};
constexpr glm::vec3 kBelly{0.12f, 0.12f, 0.15f};
constexpr glm::vec3 kNose{0.80f, 0.10f, 0.10f};
constexpr glm::vec3 kCanopy{0.10f, 0.45f, 0.75f};
constexpr glm::vec3 kMetal{0.22f, 0.22f, 0.25f};
constexpr glm::vec3 kGlow{0.95f, 0.70f, 0.20f};
constexpr glm::vec3 kMark{0.95f, 0.50f, 0.10f};

// A rectangle across a block: its middle, and half of its two sides. All in metres, in ship space.
struct Section {
    glm::vec3 center;
    glm::vec3 half_u;
    glm::vec3 half_v;
};

Section across_x(glm::vec3 center, float half_y, float half_z) {
    return {center, {0.0f, half_y, 0.0f}, {0.0f, 0.0f, half_z}};
}

Section across_y(glm::vec3 center, float half_x, float half_z) {
    return {center, {half_x, 0.0f, 0.0f}, {0.0f, 0.0f, half_z}};
}

Section across_z(glm::vec3 center, float half_x, float half_y) {
    return {center, {half_x, 0.0f, 0.0f}, {0.0f, half_y, 0.0f}};
}

// The block between two parallel sections. Different sizes give a taper, different middles a sweep.
void append_block(std::vector<SurfaceVertex>& vertices, const Section& from, const Section& to, glm::vec3 color) {
    const auto corners = [](const Section& s) {
        return std::array{s.center - s.half_u - s.half_v, s.center + s.half_u - s.half_v,
                          s.center + s.half_u + s.half_v, s.center - s.half_u + s.half_v};
    };
    const std::array a = corners(from);
    const std::array b = corners(to);
    const std::array<std::array<glm::vec3, 4>, 6> sides{{{a[0], a[1], a[2], a[3]},
                                                         {b[0], b[1], b[2], b[3]},
                                                         {a[0], a[1], b[1], b[0]},
                                                         {a[1], a[2], b[2], b[1]},
                                                         {a[2], a[3], b[3], b[2]},
                                                         {a[3], a[0], b[0], b[3]}}};
    const glm::vec3 middle = 0.5f * (from.center + to.center);
    for (const std::array<glm::vec3, 4>& side : sides) {
        const glm::vec3 normal = glm::normalize(glm::cross(side[2] - side[0], side[3] - side[1]));
        const bool outwards = glm::dot(normal, 0.25f * (side[0] + side[1] + side[2] + side[3]) - middle) > 0.0f;
        // From 0 to 1 over each side and not in metres, so that the grid draws the block's edges and nothing else.
        constexpr std::array<glm::vec2, 4> kGrid{{{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}}};
        constexpr std::array<std::size_t, 6> kForwards{0, 1, 2, 0, 2, 3};
        constexpr std::array<std::size_t, 6> kBackwards{0, 2, 1, 0, 3, 2};
        for (const std::size_t corner : outwards ? kForwards : kBackwards) {
            vertices.push_back({.position = side[corner],
                                .normal = outwards ? normal : -normal,
                                .color = color,
                                .grid = kGrid[corner]});
        }
    }
}

}  // namespace

std::vector<SurfaceVertex> make_ship_mesh() {
    std::vector<SurfaceVertex> v;
    // The hull, from the back to the nose. Short and wide, to fill the sphere that the ship collides as.
    append_block(v, across_z({0.0f, 0.05f, 1.25f}, 0.50f, 0.42f), across_z({0.0f, 0.0f, 0.20f}, 0.72f, 0.55f), kHull);
    append_block(v, across_z({0.0f, 0.0f, 0.20f}, 0.72f, 0.55f), across_z({0.0f, -0.12f, -1.10f}, 0.48f, 0.34f), kHull);
    append_block(v, across_z({0.0f, -0.12f, -1.10f}, 0.48f, 0.34f), across_z({0.0f, -0.20f, -1.85f}, 0.22f, 0.14f),
                 kNose);
    append_block(v, across_z({0.0f, -0.56f, 1.00f}, 0.42f, 0.07f), across_z({0.0f, -0.52f, -0.90f}, 0.34f, 0.07f),
                 kBelly);
    // The canopy, highest above the pilot.
    append_block(v, across_z({0.0f, 0.62f, 0.95f}, 0.24f, 0.05f), across_z({0.0f, 0.68f, 0.15f}, 0.40f, 0.26f),
                 kCanopy);
    append_block(v, across_z({0.0f, 0.68f, 0.15f}, 0.40f, 0.26f), across_z({0.0f, 0.24f, -1.05f}, 0.26f, 0.05f),
                 kCanopy);
    // The tail fin. Only one, and on top, so that up and down never look alike.
    append_block(v, across_y({0.0f, 0.45f, 0.95f}, 0.07f, 0.42f), across_y({0.0f, 1.48f, 1.10f}, 0.03f, 0.20f), kMark);
    for (const float side : {-1.0f, 1.0f}) {
        // Wings that slope down, with a pod at the end that reaches forward.
        append_block(v, across_x({side * 0.60f, 0.0f, 0.35f}, 0.14f, 0.60f),
                     across_x({side * 1.72f, -0.38f, 0.25f}, 0.06f, 0.36f), kWing);
        append_block(v, across_z({side * 1.72f, -0.38f, 0.55f}, 0.12f, 0.12f),
                     across_z({side * 1.72f, -0.38f, -0.72f}, 0.07f, 0.07f), kMark);
        // Engine, and the glow at its end.
        append_block(v, across_z({side * 0.70f, 0.22f, 1.50f}, 0.22f, 0.22f),
                     across_z({side * 0.74f, 0.18f, 0.30f}, 0.28f, 0.28f), kMetal);
        append_block(v, across_z({side * 0.70f, 0.22f, 1.53f}, 0.17f, 0.17f),
                     across_z({side * 0.70f, 0.22f, 1.49f}, 0.17f, 0.17f), kGlow);
    }
    return v;
}

}  // namespace dr::render
