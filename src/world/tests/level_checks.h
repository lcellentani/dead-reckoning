#pragma once

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <utility>
#include <vector>

#include "world/collision.h"
#include "world/level.h"

namespace dr::test {

inline glm::vec3 middle_of(const world::Cell& cell) {
    glm::vec3 sum{0.0f};
    float count = 0.0f;
    for (const world::Face& face : cell.faces) {
        for (const glm::vec3 corner : face.corners) {
            sum += corner;
            count += 1.0f;
        }
    }
    return sum / count;
}

// Everything that must hold for ships to fly in a level without falling out of it.
inline void check_level_is_closed(const world::Level& level) {
    int bad_corners = 0;
    int open_edges = 0;
    int bad_portals = 0;
    int overlaps = 0;
    for (std::size_t index = 0; index < level.cells.size(); ++index) {
        const world::Cell& cell = level.cells[index];
        std::vector<std::pair<glm::vec3, glm::vec3>> edges;
        for (const world::Face& face : cell.faces) {
            for (std::size_t i = 0; i < face.corners.size(); ++i) {
                edges.emplace_back(face.corners[i], face.corners[(i + 1) % face.corners.size()]);
            }
            // Convex: every corner is on the inner side of every face.
            for (const world::Face& other : cell.faces) {
                bad_corners += static_cast<int>(std::ranges::count_if(
                    other.corners, [&](glm::vec3 corner) { return world::distance_to_plane(face, corner) < -1e-3f; }));
            }
            if (face.portal_to != world::kWall) {
                // Each portal has a twin in the cell behind it that leads back.
                const auto& others = level.cells.at(static_cast<std::size_t>(face.portal_to)).faces;
                bad_portals += std::ranges::count_if(others, [&](const world::Face& other) {
                                   return other.portal_to == static_cast<int>(index) &&
                                          std::ranges::is_permutation(other.corners, face.corners) &&
                                          glm::dot(other.normal, face.normal) < -0.999f;
                               }) != 1;
            }
        }
        // No holes: each edge is shared by two faces, in opposite directions.
        for (const auto& [from, to] : edges) {
            open_edges += std::ranges::count(edges, std::pair{to, from}) != 1;
        }
        // No two cells share space, or a position would not say which cell it is in.
        for (const world::Face& face : cell.faces) {
            for (const glm::vec3 corner : face.corners) {
                const glm::vec3 point = glm::mix(corner, middle_of(cell), 0.1f);
                for (std::size_t other = 0; other < level.cells.size(); ++other) {
                    overlaps +=
                        other != index && std::ranges::all_of(level.cells[other].faces, [&](const world::Face& f) {
                            return world::distance_to_plane(f, point) > 0.01f;
                        });
                }
            }
        }
    }
    CHECK(bad_corners == 0);
    CHECK(open_edges == 0);
    CHECK(bad_portals == 0);
    CHECK(overlaps == 0);
}

}  // namespace dr::test
