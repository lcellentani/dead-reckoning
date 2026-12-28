#include "world/collision.h"

#include <algorithm>
#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <limits>
#include <vector>

namespace dr::world {

namespace {

struct CellSearch {
    int cell = -1;
    float depth = -std::numeric_limits<float>::infinity();
};

// The cell the point is deepest inside. On a portal, rounding can put a point just outside both cells, and then this
// still finds one of them.
CellSearch find_cell(const Level& level, glm::vec3 point) {
    CellSearch best;
    int index = 0;
    for (const Cell& cell : level.cells) {
        float depth = std::numeric_limits<float>::infinity();
        for (const Face& face : cell.faces) {
            depth = std::min(depth, distance_to_plane(face, point));
            if (depth <= best.depth) {
                break;
            }
        }
        if (depth > best.depth) {
            best = {.cell = index, .depth = depth};
        }
        ++index;
    }
    return best;
}

glm::vec3 closest_on_segment(glm::vec3 a, glm::vec3 b, glm::vec3 point) {
    const glm::vec3 edge = b - a;
    const float t = glm::dot(point - a, edge) / glm::dot(edge, edge);
    return a + glm::clamp(t, 0.0f, 1.0f) * edge;
}

glm::vec3 closest_on_face(const Face& face, glm::vec3 point) {
    glm::vec3 closest = point - distance_to_plane(face, point) * face.normal;
    float closest_squared = std::numeric_limits<float>::infinity();
    for (std::size_t i = 0; i < face.corners.size(); ++i) {
        const glm::vec3 a = face.corners[i];
        const glm::vec3 b = face.corners[(i + 1) % face.corners.size()];
        // Corners run counter-clockwise, so normal x edge points towards the middle of the face.
        if (glm::dot(glm::cross(face.normal, b - a), point - a) >= 0.0f) {
            continue;
        }
        // Outside this edge, so the closest point is on an edge, though not always on this one.
        const glm::vec3 candidate = closest_on_segment(a, b, point);
        const glm::vec3 offset = point - candidate;
        if (glm::dot(offset, offset) < closest_squared) {
            closest_squared = glm::dot(offset, offset);
            closest = candidate;
        }
    }
    return closest;
}

}  // namespace

std::optional<Contact> deepest_contact(const Level& level, glm::vec3 center, float radius) {
    const int start = cell_at(level, center);
    if (start < 0) {
        return std::nullopt;
    }
    std::optional<Contact> deepest;
    // Grows while we walk it: every portal the sphere reaches adds the cell behind it.
    std::vector<int> cells{start};
    for (std::size_t i = 0; i < cells.size(); ++i) {
        for (const Face& face : level.cells[static_cast<std::size_t>(cells[i])].faces) {
            if (distance_to_plane(face, center) >= radius) {
                continue;
            }
            const glm::vec3 from_wall = center - closest_on_face(face, center);
            const float distance = glm::length(from_wall);
            if (distance >= radius) {
                continue;
            }
            if (face.portal_to != kWall) {
                if (std::ranges::find(cells, face.portal_to) == cells.end()) {
                    cells.push_back(face.portal_to);
                }
            } else if (!deepest || radius - distance > deepest->depth) {
                // With the centre exactly on the wall there is no direction to take, except the wall's own.
                const glm::vec3 normal = distance > 0.0f ? from_wall / distance : face.normal;
                deepest = Contact{.normal = normal, .depth = radius - distance};
            }
        }
    }
    return deepest;
}

int cell_at(const Level& level, glm::vec3 point) {
    return find_cell(level, point).cell;
}

float depth_inside(const Level& level, glm::vec3 point) {
    return find_cell(level, point).depth;
}

}  // namespace dr::world
