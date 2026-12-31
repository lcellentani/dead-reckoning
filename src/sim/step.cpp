#include "sim/step.h"

#include <cstddef>

#include "sim/bump.h"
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
        ship = turn_ship(ship, inputs[i]);
        ship = thrust_ship(ship, inputs[i], next.flight);
        ship = move_ship(ship, level);
    }
    next.ships = bump_ships(next.ships, level);
    return next;
}

}  // namespace dr::sim
