#include "world/level.h"

#include <glm/geometric.hpp>
#include <utility>

namespace dr::world {

Face make_face(std::vector<glm::vec3> corners, glm::vec3 color) {
    const glm::vec3 first_edge = corners[1] - corners[0];
    const glm::vec3 second_edge = corners[2] - corners[1];
    const glm::vec3 normal = glm::normalize(glm::cross(first_edge, second_edge));
    return {.corners = std::move(corners), .color = color, .normal = normal, .portal_to = kWall};
}

float distance_to_plane(const Face& face, glm::vec3 point) {
    return glm::dot(point - face.corners[0], face.normal);
}

glm::vec3 middle_of(const Cell& cell) {
    glm::vec3 sum{0.0f};
    float count = 0.0f;
    for (const Face& face : cell.faces) {
        for (const glm::vec3 corner : face.corners) {
            sum += corner;
            count += 1.0f;
        }
    }
    return sum / count;
}

}  // namespace dr::world
