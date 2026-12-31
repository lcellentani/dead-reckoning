#include "../ship_mesh.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <glm/geometric.hpp>

using namespace dr;

TEST_CASE("the ship is about 4 m from wingtip to wingtip, and no part is more than 2 m from its middle") {
    float reach = 0.0f;
    float half_width = 0.0f;
    for (const render::SurfaceVertex& vertex : render::make_ship_mesh()) {
        reach = std::max(reach, glm::length(vertex.position));
        half_width = std::max(half_width, vertex.position.x);
    }
    CHECK(reach <= render::kShipReach);
    CHECK(half_width > 1.8f);
}

TEST_CASE("every triangle of the ship can be seen from the side its normal points to") {
    const auto vertices = render::make_ship_mesh();
    REQUIRE(vertices.size() % 3 == 0);
    for (std::size_t i = 0; i < vertices.size(); i += 3) {
        const glm::vec3 front = glm::cross(vertices[i + 1].position - vertices[i].position,
                                           vertices[i + 2].position - vertices[i].position);
        CHECK(glm::dot(front, vertices[i].normal) > 0.0f);
    }
}
