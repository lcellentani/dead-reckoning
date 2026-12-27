#include "sim/spawn.h"

namespace dr::sim {

std::optional<int> spawn_ship(GameState& state, const world::Level& level) {
    int index = 0;
    for (Ship& ship : state.ships) {
        if (!ship.active) {
            ship = Ship{.active = true, .position = level.spawn_position};
            return index;
        }
        ++index;
    }
    return std::nullopt;
}

}  // namespace dr::sim
