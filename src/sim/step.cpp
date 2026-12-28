#include "sim/step.h"

#include <cstddef>

#include "sim/flight.h"
#include "sim/wall_hit.h"

namespace dr::sim {

GameState step(const GameState& state, const ShipInputs& inputs, const world::Level& level) {
    GameState next = state;
    ++next.tick;
    for (std::size_t i = 0; i < next.ships.size(); ++i) {
        Ship& ship = next.ships[i];
        if (!ship.active) {
            continue;
        }
        const glm::vec3 arriving = ship.velocity;
        ship = turn_ship(ship, inputs[i]);
        ship = thrust_ship(ship, inputs[i], next.flight);
        ship = move_ship(ship, arriving, level);
    }
    return next;
}

}  // namespace dr::sim
