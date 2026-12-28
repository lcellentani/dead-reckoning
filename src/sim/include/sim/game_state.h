#pragma once

#include <array>
#include <cstdint>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <type_traits>

namespace dr::sim {

inline constexpr int kMaxShips = 8;

struct Ship {
    // False for a free slot. The other fields then mean nothing.
    bool active = false;
    glm::vec3 position{0.0f};
    // In world space, m/s. Not tied to where the nose points.
    glm::vec3 velocity{0.0f};
    // Rotates from ship space to world space. Always unit length.
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};

    // Compares every field, also ones added later. The message tests rely on that.
    bool operator==(const Ship&) const = default;
};

// How every ship flies. In the state, and not constants, so that it can be tuned while flying, and so that a client
// always knows the values the server uses. Prediction will need that in M2.
struct Flight {
    // Straight ahead, m/s. The other directions are fractions of it: see flight.h.
    float top_speed = 25.0f;
    // Per second. A high drag means a quick launch and a short glide, and a low one the opposite. The glide after full
    // speed is about top_speed / drag metres.
    float drag = 2.9f;

    bool operator==(const Flight&) const = default;
};

struct GameState {
    std::uint32_t tick = 0;
    Flight flight;
    // A ship is named by its index here, everywhere: messages, server, client.
    std::array<Ship, kMaxShips> ships;

    bool operator==(const GameState&) const = default;
};

// From M2 the client saves and rewinds the state many times a second. That is a plain copy only while this holds.
static_assert(std::is_trivially_copyable_v<GameState>);

}  // namespace dr::sim
