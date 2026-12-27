#include "sim/step.h"

#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "sim/tick.h"

namespace dr::sim {

namespace {

constexpr float kBoostFactor = 2.0f;
// Both are per axis, and axes add up: moving forward and sideways at once is 1.41 times as fast as moving forward, and
// all three axes together 1.73 times. Whether to keep that is a decision for M1.
constexpr float kMoveSpeed = 6.0f;  // m/s
constexpr float kTurnSpeed = 2.5f;  // rad/s

// The ship is a placeholder until M1: it starts and stops at once and passes through walls. See decision 11.
Ship move_ship(Ship ship, const Input& input) {
    constexpr float kDt = static_cast<float>(kTickSeconds);

    // Clamped here and not in the client, because a client can send anything.
    const glm::vec3 turn = glm::clamp(input.turn, -1.0f, 1.0f) * kTurnSpeed * kDt;
    const float angle = glm::length(turn);
    if (angle > 0.0f) {
        // Multiplying on the right turns around the ship's own axes, not the world's.
        ship.orientation = glm::normalize(ship.orientation * glm::angleAxis(angle, turn / angle));
    }
    float speed = kMoveSpeed;
    if (input.boost_active) speed *= kBoostFactor;
    ship.position += ship.orientation * (glm::clamp(input.move, -1.0f, 1.0f) * speed * kDt);
    return ship;
}

}  // namespace

GameState step(const GameState& state, const ShipInputs& inputs) {
    GameState next = state;
    ++next.tick;
    for (std::size_t i = 0; i < next.ships.size(); ++i) {
        if (next.ships[i].active) {
            next.ships[i] = move_ship(next.ships[i], inputs[i]);
        }
    }
    return next;
}

}  // namespace dr::sim
