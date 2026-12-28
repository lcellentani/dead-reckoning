#include "sim/wall_hit.h"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>

#include "sim/tick.h"
#include "world/collision.h"

namespace dr::sim {

namespace {

// The ship moves in steps no longer than this, and is pushed out of the walls after each. Because it is less than the
// ship's radius, the centre can never get past a wall in one step, however fast the ship is.
constexpr float kMaxStep = 0.5f * kShipRadius;

// Being pushed out of one wall can push the ship into another. In a sharp corner the overlap shrinks with every push,
// and what is left after the last one is too small to see. The next step continues from there.
constexpr int kMaxPushes = 12;

}  // namespace

Ship move_ship(Ship ship, glm::vec3 arriving, const world::Level& level) {
    constexpr float kDt = static_cast<float>(kTickSeconds);
    const int steps = std::max(1, static_cast<int>(std::ceil(glm::length(ship.velocity) * kDt / kMaxStep)));

    for (int step = 0; step < steps; ++step) {
        ship.position += ship.velocity * (kDt / static_cast<float>(steps));

        for (int push = 0; push < kMaxPushes; ++push) {
            const auto contact = world::deepest_contact(level, ship.position, kShipRadius);
            if (!contact) {
                break;
            }
            ship.position += contact->normal * contact->depth;

            // Only the speed into the wall changes. The rest carries the ship along it, so it slides.
            const float speed_in = -glm::dot(ship.velocity, contact->normal);
            const float arriving_in = std::max(0.0f, -glm::dot(arriving, contact->normal));
            if (speed_in > 0.0f) {
                ship.velocity += contact->normal * (speed_in + kBounce * std::min(speed_in, arriving_in));
            }
            // This part has now had its bounce.
            arriving += contact->normal * arriving_in;
        }
    }
    return ship;
}

}  // namespace dr::sim
