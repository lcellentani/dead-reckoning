#pragma once

#include <cstdint>
#include <glm/vec3.hpp>

namespace dr::sim {

// One player's controls for one tick. They say what the player asks for; how the ship answers is in flight.h.
struct Input {
    // The client's own tick number. It only orders one client's inputs; it is not the server's tick.
    std::uint32_t tick = 0;
    // Thrust along the ship's axes: +X right, +Y up, -Z forward. Each is -1..1, where 1 is all there is. The axes are
    // limited separately, so using several at once is faster than using one.
    glm::vec3 move{0.0f};
    // How fast to turn, in rad/s, around the ship's axes by the right-hand rule: +X nose up, +Y nose left, +Z roll
    // left. A speed and not a share of some maximum, because a mouse asks for an exact angle.
    glm::vec3 turn{0.0f};
    // Slowly roll the ship upright in the world while turn.z is zero.
    bool auto_level = false;

    // Compares every field, also ones added later. The message tests rely on that.
    bool operator==(const Input&) const = default;
};

}  // namespace dr::sim
