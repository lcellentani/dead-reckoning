#pragma once

#include <cstdint>
#include <glm/vec3.hpp>

#include "sim/game_state.h"
#include "sim/input.h"

namespace dr::client {

// Measures the flight, so that what the player feels can be compared with numbers.
struct FlightMeter {
    // The last finished glide: from letting go of all thrust until the ship is slower than kStoppedShare. Zero before
    // the first. Thrusting again before that point cancels it.
    float glide_metres = 0.0f;
    float glide_seconds = 0.0f;

    // The glide under way.
    bool gliding = false;
    glm::vec3 released_at{0.0f};
    std::uint32_t released_tick = 0;
};

// Slower than this share of top speed counts as stopped.
inline constexpr float kStoppedShare = 0.02f;

bool is_stopped(const sim::Ship& ship, const sim::Flight& flight);

// Call once per tick, with the ship as it is after that tick's input.
void update(FlightMeter& meter, const sim::Input& input, const sim::Ship& ship, const sim::GameState& state);

}  // namespace dr::client
