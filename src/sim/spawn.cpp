#include "sim/spawn.h"

#include <algorithm>
#include <cstddef>
#include <glm/geometric.hpp>
#include <limits>

namespace dr::sim {

namespace {

float distance_to_nearest_ship(const GameState& state, glm::vec3 point) {
    float nearest = std::numeric_limits<float>::infinity();
    for (const Ship& ship : state.ships) {
        if (ship.active) {
            nearest = std::min(nearest, glm::distance(ship.position, point));
        }
    }
    return nearest;
}

}  // namespace

std::optional<int> spawn_ship(GameState& state, const world::Level& level) {
    const auto free_slot = std::ranges::find(state.ships, false, &Ship::active);
    if (free_slot == state.ships.end()) {
        return std::nullopt;
    }
    // The first of the best ones, so the same state always gives the same spot.
    const world::SpawnSpot& spot = *std::ranges::max_element(
        level.spawn_spots, {},
        [&state](const world::SpawnSpot& candidate) { return distance_to_nearest_ship(state, candidate.position); });
    *free_slot = Ship{.active = true, .position = spot.position, .orientation = spot.orientation};
    return static_cast<int>(free_slot - state.ships.begin());
}

void remove_ship(GameState& state, int ship) {
    state.ships[static_cast<std::size_t>(ship)] = Ship{};
}

}  // namespace dr::sim
