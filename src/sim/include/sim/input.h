#pragma once

#include <cstdint>
#include <glm/vec3.hpp>

namespace dr::sim {

// One player's controls for one tick. Each axis is -1..1, where 1 is full speed along that axis. The axes
// are limited separately, so using several at once is faster than using one.
struct Input {
    // The client's own tick number. It only orders one client's inputs; it is not the server's tick.
    std::uint32_t tick = 0;
    // Along the ship's axes: +X right, +Y up, -Z forward.
    glm::vec3 move{0.0f};
    // Around the ship's axes, by the right-hand rule: +X nose up, +Y nose left, +Z roll left.
    glm::vec3 turn{0.0f};

    // Compares every field, also ones added later. The message tests rely on that.
    bool operator==(const Input&) const = default;
};

}  // namespace dr::sim
