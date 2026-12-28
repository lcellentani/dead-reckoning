#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include "one_ship.h"
#include "sim/tick.h"
#include "world/collision.h"
#include "world/test_level.h"

using namespace dr;

namespace {

// Turns the nose to the target and flies there, using only what a player has.
sim::Input steer_towards(const sim::Ship& ship, glm::vec3 target) {
    const glm::vec3 to_target = glm::inverse(ship.orientation) * (target - ship.position);
    const glm::vec3 velocity = glm::inverse(ship.orientation) * ship.velocity;
    // Aims where the glide will not reach, so that it slows down in time.
    const glm::vec3 wanted = to_target - 0.35f * velocity;
    return {.move = glm::clamp(0.5f * wanted, -1.0f, 1.0f),
            .turn = {3.0f * std::atan2(to_target.y, std::abs(to_target.z) + 1.0f),
                     3.0f * std::atan2(-to_target.x, std::abs(to_target.z) + 1.0f), 0.0f}};
}

}  // namespace

TEST_CASE("a ship flies the whole loop of the test level") {
    const world::Level level = world::make_test_level();
    sim::GameState state = test::one_ship(level);
    int ticks = 0;
    for (const glm::vec3 target : world::test_level_lap()) {
        CAPTURE(target.x);
        CAPTURE(target.y);
        CAPTURE(target.z);
        while (glm::distance(state.ships[0].position, target) > 2.0f) {
            state = test::run_ticks(state, steer_towards(state.ships[0], target), 1, level);
            REQUIRE(world::depth_inside(level, state.ships[0].position) > -0.001f);
            ++ticks;
            REQUIRE(ticks < 120 * sim::kTicksPerSecond);
        }
    }
    MESSAGE("one lap took " << ticks * sim::kTickSeconds << " s");
}
