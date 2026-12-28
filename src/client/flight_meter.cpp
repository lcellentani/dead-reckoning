#include "client/flight_meter.h"

#include <glm/geometric.hpp>

#include "sim/tick.h"

namespace dr::client {

bool is_stopped(const sim::Ship& ship, const sim::Flight& flight) {
    return glm::length(ship.velocity) < kStoppedShare * flight.top_speed;
}

void update(FlightMeter& meter, const sim::Input& input, const sim::Ship& ship, const sim::GameState& state) {
    if (input.move != glm::vec3{0.0f}) {
        meter.gliding = true;
        meter.released_at = ship.position;
        meter.released_tick = state.tick;
    } else if (meter.gliding && is_stopped(ship, state.flight)) {
        meter.gliding = false;
        meter.glide_metres = glm::distance(ship.position, meter.released_at);
        meter.glide_seconds = static_cast<float>((state.tick - meter.released_tick) * sim::kTickSeconds);
    }
}

}  // namespace dr::client
