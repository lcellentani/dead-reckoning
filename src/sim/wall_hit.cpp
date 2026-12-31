#include "sim/wall_hit.h"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>

#include "sim/tick.h"
#include "world/collision.h"

namespace dr::sim {

namespace {

// Being pushed out of one wall can push the ship into another. In a sharp corner the overlap shrinks with every push,
// and what is left after the last one is too small to see. The next step continues from there.
constexpr int kMaxPushes = 12;

}  // namespace

Ship move_ship(Ship ship, const world::Level& level) {
    constexpr float kDt = static_cast<float>(kTickSeconds);
    const int steps = std::max(1, static_cast<int>(std::ceil(glm::length(ship.velocity) * kDt / kMaxStep)));

    for (int step = 0; step < steps; ++step) {
        ship.position += ship.velocity * (kDt / static_cast<float>(steps));
        ship = push_out_of_walls(ship, level);
    }
    return ship;
}

Ship push_out_of_walls(Ship ship, const world::Level& level) {
    for (int push = 0; push < kMaxPushes; ++push) {
        const auto contact = world::deepest_contact(level, ship.position, kShipRadius);
        if (!contact) {
            break;
        }
        ship.position += contact->normal * contact->depth;

        // Only the speed into the wall changes. The rest carries the ship along it, so it slides.
        const float speed_in = -glm::dot(ship.velocity, contact->normal);
        if (speed_in > 0.0f) {
            ship.velocity += contact->normal * (1.0f + kWallBounce) * speed_in;
        }
    }
    return ship;
}

}  // namespace dr::sim
