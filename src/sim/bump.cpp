#include "sim/bump.h"

#include <algorithm>
#include <cstddef>
#include <glm/geometric.hpp>

#include "sim/wall_hit.h"

namespace dr::sim {

namespace {

// Parting two ships can push one into a third, or a wall can push it back into the first. What is left halves with
// every round, and the next tick goes on from there.
constexpr int kMaxRounds = 12;

struct Pair {
    Ship first;
    Ship second;
};

bool overlap(const Ship& a, const Ship& b) {
    return a.active && b.active && glm::distance(a.position, b.position) < 2.0f * kShipRadius;
}

Pair push_ships_apart(Ship first, Ship second) {
    const glm::vec3 between = second.position - first.position;
    const float distance = glm::length(between);
    // Two ships in exactly the same place have no direction to part in. Any will do, if it is always the same one.
    const glm::vec3 normal = distance > 0.0f ? between / distance : glm::vec3{0.0f, 1.0f, 0.0f};

    // No further than a wall allows in one go: see push_out_of_walls.
    const float push = std::min(kShipRadius - 0.5f * distance, kMaxStep);
    first.position -= push * normal;
    second.position += push * normal;

    // Only the speed towards each other changes, so ships that brush past keep going.
    const float closing_speed = glm::dot(first.velocity - second.velocity, normal);
    if (closing_speed > 0.0f) {
        const glm::vec3 change = 0.5f * (1.0f + kBumpBounce) * closing_speed * normal;
        first.velocity -= change;
        second.velocity += change;
    }
    return {.first = first, .second = second};
}

}  // namespace

std::array<Ship, kMaxShips> bump_ships(std::array<Ship, kMaxShips> ships, const world::Level& level) {
    for (int round = 0; round < kMaxRounds; ++round) {
        bool any = false;
        for (std::size_t a = 0; a < ships.size(); ++a) {
            for (std::size_t b = a + 1; b < ships.size(); ++b) {
                if (!overlap(ships[a], ships[b])) {
                    continue;
                }
                any = true;
                const Pair apart = push_ships_apart(ships[a], ships[b]);
                // Walls have the last word: ships may overlap for a moment, but none ever leaves the level.
                ships[a] = push_out_of_walls(apart.first, level);
                ships[b] = push_out_of_walls(apart.second, level);
            }
        }
        if (!any) {
            break;
        }
    }
    return ships;
}

}  // namespace dr::sim
