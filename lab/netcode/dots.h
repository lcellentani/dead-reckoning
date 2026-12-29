#pragma once

#include <cstdint>

namespace dr::lab {

inline constexpr float kLineLength = 20.0f;  // metres
inline constexpr float kDotSpeed = 8.0f;     // metres per second

// Where both dots are, in metres from the left end of the line. This is the lab's whole game state.
struct Dots {
    float own = 10.0f;
    float remote = 4.0f;

    bool operator==(const Dots&) const = default;
};

// The rule of this game, for one tick. Direction: -1 is left, 1 is right, 0 stands still.
//
// A dot starts and stops at once. The game's ships glide, which would soften exactly what the lab wants to show.
[[nodiscard]] float move_dot(float position, float direction);

// Stands in for the other player, who runs from side to side and rests at each end.
[[nodiscard]] float remote_direction(std::uint32_t tick);

// Part of the way from one tick to the next, because frames do not line up with ticks. Fraction: 0..1.
[[nodiscard]] Dots blend(const Dots& previous, const Dots& latest, float fraction);

}  // namespace dr::lab
