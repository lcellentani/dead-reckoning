#include "world/test_room.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <glm/geometric.hpp>
#include <utility>
#include <vector>

using namespace dr;

namespace {

// Distance in front of the face, so positive means inside the cell.
float distance_to_face(const world::Face& face, glm::vec3 point) {
    return glm::dot(point - face.corners[0], world::face_normal(face));
}

}  // namespace

TEST_CASE("the test room is convex: every corner is on the inner side of every face") {
    const world::Level level = world::make_test_room();
    const world::Cell& room = level.cells.at(0);
    for (const world::Face& face : room.faces) {
        for (const world::Face& other : room.faces) {
            for (const glm::vec3 corner : other.corners) {
                CHECK(distance_to_face(face, corner) > -1e-4f);
            }
        }
    }
}

TEST_CASE("the test room has no holes: each edge is shared by two faces, in opposite directions") {
    const world::Level level = world::make_test_room();
    std::vector<std::pair<glm::vec3, glm::vec3>> edges;
    for (const world::Face& face : level.cells.at(0).faces) {
        for (std::size_t i = 0; i < face.corners.size(); ++i) {
            edges.emplace_back(face.corners[i], face.corners[(i + 1) % face.corners.size()]);
        }
    }
    for (const auto& [from, to] : edges) {
        CHECK(std::ranges::count(edges, std::pair{to, from}) == 1);
    }
}

TEST_CASE("the spawn point and the light are inside the test room") {
    const world::Level level = world::make_test_room();
    for (const world::Face& face : level.cells.at(0).faces) {
        CHECK(distance_to_face(face, level.spawn_position) > 1.0f);
        CHECK(distance_to_face(face, level.light_position) > 1.0f);
    }
}
