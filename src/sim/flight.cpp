#include "sim/flight.h"

#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "sim/tick.h"

namespace dr::sim {

namespace {

constexpr float kDt = static_cast<float>(kTickSeconds);

// How quickly auto-level takes away the roll that is left, per second. A 90 degree roll is below 1 degree after 1.8 s.
constexpr float kLevelRate = 2.5f;

// Below this a ship without thrust stops dead. Drag alone would let it creep for ever, and nobody can see 5 cm/s.
constexpr float kRestSpeed = 0.05f;  // m/s

glm::quat level_a_little(glm::quat orientation) {
    // Where the world's up is, seen from the ship. A level ship has it straight above, with x at zero.
    const glm::vec3 up = glm::inverse(orientation) * glm::vec3{0.0f, 1.0f, 0.0f};
    const float roll = std::atan2(-up.x, up.y);
    // With the nose straight up or down there is no level, and close to it the roll swings wildly. So the strength
    // fades out with the part of `up` that lies across the nose, and is zero there.
    const float strength = glm::length(glm::vec2{up.x, up.y});
    const float turn = roll * (1.0f - std::exp(-kLevelRate * strength * kDt));
    return glm::normalize(orientation * glm::angleAxis(turn, glm::vec3{0.0f, 0.0f, 1.0f}));
}

}  // namespace

Ship turn_ship(Ship ship, const Input& input) {
    const glm::vec3 turn = glm::clamp(input.turn, -kMaxTurnSpeed, kMaxTurnSpeed) * kDt;
    const float angle = glm::length(turn);
    if (angle > 0.0f) {
        // Multiplying on the right turns around the ship's own axes, not the world's.
        ship.orientation = glm::normalize(ship.orientation * glm::angleAxis(angle, turn / angle));
    }
    if (input.auto_level && input.turn.z == 0.0f) {
        ship.orientation = level_a_little(ship.orientation);
    }
    return ship;
}

Ship thrust_ship(Ship ship, const Input& input, const Flight& flight) {
    // Clamped here and not in the client, because a client can send anything.
    const glm::vec3 move = glm::clamp(input.move, -1.0f, 1.0f);

    // Constant thrust and a drag proportional to speed pull the velocity towards thrust / drag, along an exponential.
    // So we say which velocity the ship is pulled towards, and drag says how fast. One number sets launch and stop.
    const glm::vec3 axis_speed =
        flight.top_speed * glm::vec3{kSidewaysSpeed, kSidewaysSpeed, move.z > 0.0f ? kReverseSpeed : 1.0f};
    // In world space, so that turning the nose does not turn a glide. That is what makes the ship feel heavy.
    const glm::vec3 target = ship.orientation * (move * axis_speed);
    ship.velocity = target + (ship.velocity - target) * std::exp(-flight.drag * kDt);

    if (move == glm::vec3{0.0f} && glm::length(ship.velocity) < kRestSpeed) {
        ship.velocity = glm::vec3{0.0f};
    }
    return ship;
}

}  // namespace dr::sim
