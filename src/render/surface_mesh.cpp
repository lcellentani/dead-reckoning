#include "surface_mesh.h"

#include <cstddef>
#include <glm/geometric.hpp>

namespace dr::render {

namespace {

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

}  // namespace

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

std::vector<SurfaceVertex> make_ship_mesh() {
    constexpr float kHalf = 0.5f;
    constexpr glm::vec3 kGrey{0.5f, 0.5f, 0.5f};
    constexpr glm::vec3 kRed{0.8f, 0.1f, 0.1f};

    // Each side is given by its outward direction and the direction of its first edge.
    struct Side {
        glm::vec3 out;
        glm::vec3 right;
        glm::vec3 color;
    };

    constexpr Side kSides[] = {
        {{0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, kRed}, {{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, kGrey},
        {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, kGrey}, {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, kGrey},
        {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, kGrey},  {{0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, kGrey},
    };

    std::vector<SurfaceVertex> vertices;
    for (const Side& side : kSides) {
        const glm::vec3 up = glm::cross(side.out, side.right);
        append_face(vertices,
                    world::make_face({kHalf * (side.out - side.right - up), kHalf * (side.out + side.right - up),
                                      kHalf * (side.out + side.right + up), kHalf * (side.out - side.right + up)},
                                     side.color));
    }
    return vertices;
}

}  // namespace dr::render
