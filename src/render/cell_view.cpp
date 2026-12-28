#include "cell_view.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <glm/geometric.hpp>

namespace dr::render {

namespace {

// Four strips just inside the portal's edges. Both cells have a face for the same portal, each visible from its own
// side, so there is always one to see.
void append_portal_frame(std::vector<SurfaceVertex>& vertices, const world::Face& portal) {
    constexpr float kWidth = 0.15f;  // metres
    // Brighter than white, so that it is still bright where little light falls on it.
    constexpr glm::vec3 kColor{4.0f};

    const std::vector<glm::vec3>& outer = portal.corners;
    const std::size_t count = outer.size();
    // Along the face, away from the edge that starts at corner i.
    const auto inwards = [&](std::size_t i) {
        return glm::normalize(glm::cross(portal.normal, outer[(i + 1) % count] - outer[i]));
    };
    std::vector<glm::vec3> inner;
    for (std::size_t i = 0; i < count; ++i) {
        // The point that is kWidth away from both edges that meet in this corner.
        const glm::vec3 a = inwards((i + count - 1) % count);
        const glm::vec3 b = inwards(i);
        inner.push_back(outer[i] + kWidth * (a + b) / (1.0f + glm::dot(a, b)));
    }
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t next = (i + 1) % count;
        append_face(vertices, world::make_face({outer[i], outer[next], inner[next], inner[i]}, kColor));
    }
}

}  // namespace

std::vector<glm::vec3> pick_cell_colors(const world::Level& level) {
    constexpr std::array<glm::vec3, 6> kPalette{{{0.75f, 0.2f, 0.15f},
                                                 {0.2f, 0.55f, 0.2f},
                                                 {0.2f, 0.3f, 0.8f},
                                                 {0.75f, 0.55f, 0.1f},
                                                 {0.55f, 0.25f, 0.7f},
                                                 {0.15f, 0.55f, 0.6f}}};
    std::vector<glm::vec3> colors;
    for (std::size_t cell = 0; cell < level.cells.size(); ++cell) {
        const auto taken = [&](glm::vec3 color) {
            return std::ranges::any_of(level.cells[cell].faces, [&](const world::Face& face) {
                const auto neighbour = static_cast<std::size_t>(face.portal_to);
                return face.portal_to != world::kWall && neighbour < cell && colors[neighbour] == color;
            });
        };
        // Starting at another colour each time uses the whole palette, and not only the first few.
        std::size_t pick = cell;
        for (std::size_t tried = 0; tried < kPalette.size() && taken(kPalette[pick % kPalette.size()]); ++tried) {
            ++pick;
        }
        colors.push_back(kPalette[pick % kPalette.size()]);
    }
    return colors;
}

std::vector<SurfaceVertex> make_cell_view_mesh(const world::Level& level) {
    const std::vector<glm::vec3> colors = pick_cell_colors(level);
    std::vector<SurfaceVertex> vertices;
    for (std::size_t cell = 0; cell < level.cells.size(); ++cell) {
        for (world::Face face : level.cells[cell].faces) {
            if (face.portal_to == world::kWall) {
                face.color = colors[cell];
                append_face(vertices, face);
            } else {
                append_portal_frame(vertices, face);
            }
        }
    }
    return vertices;
}

}  // namespace dr::render
