#include "../cell_view.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <glm/geometric.hpp>

#include "world/test_level.h"

using namespace dr;

TEST_CASE("cells joined by a portal have different colours in the cell view") {
    const world::Level level = world::make_test_level();
    const std::vector<glm::vec3> colors = render::pick_cell_colors(level);
    REQUIRE(colors.size() == level.cells.size());
    for (std::size_t cell = 0; cell < level.cells.size(); ++cell) {
        for (const world::Face& face : level.cells[cell].faces) {
            if (face.portal_to != world::kWall) {
                CHECK(colors[cell] != colors[static_cast<std::size_t>(face.portal_to)]);
            }
        }
    }
}

TEST_CASE("a portal's frame lies inside the portal, is equally wide on every side, and faces into the cell") {
    // A cell that is nothing but one slanted portal.
    world::Face portal =
        world::make_face({{0.0f, 0.0f, 0.0f}, {6.0f, 0.0f, 0.0f}, {5.0f, 4.0f, 0.0f}, {1.0f, 4.0f, 0.0f}}, {});
    portal.portal_to = 0;
    const std::vector<render::SurfaceVertex> frame = render::make_cell_view_mesh({.cells = {{.faces = {portal}}}});
    REQUIRE(frame.size() == 4 * 6);
    for (const render::SurfaceVertex& vertex : frame) {
        CHECK(glm::distance(vertex.normal, portal.normal) < 0.001f);
        // The distance to the nearest edge: either on it, or one frame width in.
        float nearest = 1000.0f;
        for (std::size_t i = 0; i < 4; ++i) {
            const glm::vec3 edge = portal.corners[(i + 1) % 4] - portal.corners[i];
            const glm::vec3 inwards = glm::normalize(glm::cross(portal.normal, edge));
            nearest = glm::min(nearest, glm::dot(vertex.position - portal.corners[i], inwards));
        }
        CHECK((glm::abs(nearest) < 0.001f || glm::abs(nearest - 0.15f) < 0.001f));
    }
}
