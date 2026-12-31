#include "surface_mesh.h"

#include <cstddef>
#include <glm/geometric.hpp>

namespace dr::render {

void append_face(std::vector<SurfaceVertex>& vertices, const world::Face& face) {
    const glm::vec3 normal = face.normal;
    const glm::vec3 origin = face.corners[0];
    const glm::vec3 grid_x = glm::normalize(face.corners[1] - origin);
    const glm::vec3 grid_y = glm::cross(normal, grid_x);

    const auto append = [&](glm::vec3 corner) {
        vertices.push_back({.position = corner,
                            .normal = normal,
                            .color = face.color,
                            .grid = {glm::dot(corner - origin, grid_x), glm::dot(corner - origin, grid_y)}});
    };
    // A fan around the first corner. It covers the face because faces are convex.
    for (std::size_t i = 2; i < face.corners.size(); ++i) {
        append(face.corners[0]);
        append(face.corners[i - 1]);
        append(face.corners[i]);
    }
}

std::vector<SurfaceVertex> make_level_mesh(const world::Level& level) {
    std::vector<SurfaceVertex> vertices;
    for (const world::Cell& cell : level.cells) {
        for (const world::Face& face : cell.faces) {
            if (face.portal_to == world::kWall) {
                append_face(vertices, face);
            }
        }
    }
    return vertices;
}

}  // namespace dr::render
