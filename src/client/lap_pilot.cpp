#include "client/lap_pilot.h"

#include <cmath>
#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <limits>

namespace dr::client {

namespace {

// How far along the lap it aims ("pure pursuit"). Further is faster, but cuts corners more.
constexpr float kLookAhead = 8.0f;  // metres

// The point of the lap that lies kLookAhead further on than the one nearest to the ship.
glm::vec3 point_ahead(glm::vec3 position, std::span<const glm::vec3> lap) {
    float least_distance = std::numeric_limits<float>::infinity();
    std::size_t leg = 0;
    glm::vec3 point{0.0f};
    for (std::size_t i = 0; i + 1 < lap.size(); ++i) {
        const glm::vec3 along = lap[i + 1] - lap[i];
        const float share = glm::clamp(glm::dot(position - lap[i], along) / glm::dot(along, along), 0.0f, 1.0f);
        const glm::vec3 nearest = lap[i] + share * along;
        if (glm::distance(position, nearest) < least_distance) {
            least_distance = glm::distance(position, nearest);
            leg = i;
            point = nearest;
        }
    }
    float left = kLookAhead;
    while (glm::distance(point, lap[leg + 1]) < left) {
        left -= glm::distance(point, lap[leg + 1]);
        point = lap[leg + 1];
        leg = (leg + 1) % (lap.size() - 1);
    }
    return point + left * glm::normalize(lap[leg + 1] - point);
}

}  // namespace

sim::Input fly_lap(const sim::Ship& ship, std::span<const glm::vec3> lap) {
    // Both as the ship sees them.
    const glm::quat ship_from_world = glm::inverse(ship.orientation);
    const glm::vec3 to_target = ship_from_world * (point_ahead(ship.position, lap) - ship.position);
    const glm::vec3 velocity = ship_from_world * ship.velocity;

    // Thrusts to where the glide will not take it anyway, so that it slows down in time for a corner.
    const glm::vec3 missing = to_target - 0.35f * velocity;
    // The 1 m keeps the turn calm when the target is right beside the ship.
    const float ahead = std::abs(to_target.z) + 1.0f;
    return {.move = glm::clamp(0.5f * missing, -1.0f, 1.0f),
            .turn = {3.0f * std::atan2(to_target.y, ahead), 3.0f * std::atan2(-to_target.x, ahead), 0.0f},
            .auto_level = true};
}

}  // namespace dr::client
