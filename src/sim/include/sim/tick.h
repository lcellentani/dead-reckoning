#pragma once

namespace dr::sim {

inline constexpr int kTicksPerSecond = 60;

// Every step advances the game by exactly this much, whatever the frame rate.
inline constexpr double kTickSeconds = 1.0 / kTicksPerSecond;

}  // namespace dr::sim
