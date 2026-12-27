#include "world/level.h"

#include <glm/geometric.hpp>

namespace dr::world {

glm::vec3 face_normal(const Face& face) {
    const glm::vec3 first_edge = face.corners[1] - face.corners[0];
    const glm::vec3 second_edge = face.corners[2] - face.corners[1];
    return glm::normalize(glm::cross(first_edge, second_edge));
}

}  // namespace dr::world
