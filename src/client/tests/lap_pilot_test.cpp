#include "client/lap_pilot.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <random>
#include <vector>

#include "sim/step.h"
#include "sim/tick.h"
#include "sim/wall_hit.h"
#include "world/collision.h"
#include "world/test_level.h"

using namespace dr;

namespace {

// Flies the lap until the ship has passed these points in order. Returns how many ticks that took, or -1 if it is not
// done after a minute.
int ticks_until_through(const sim::Ship& ship, const world::Level& level, const std::vector<glm::vec3>& lap,
                        const std::vector<glm::vec3>& points) {
    sim::GameState state;
    state.ships[0] = ship;
    std::size_t next = 0;
    for (int tick = 0; tick < 60 * sim::kTicksPerSecond; ++tick) {
        sim::ShipInputs inputs{};
        inputs[0] = client::fly_lap(state.ships[0], lap);
        state = sim::step(state, inputs, level);
        REQUIRE(world::depth_inside(level, state.ships[0].position) > -0.001f);
        if (glm::distance(state.ships[0].position, points[next]) < 5.0f && ++next == points.size()) {
            return tick + 1;
        }
    }
    return -1;
}

}  // namespace

TEST_CASE("the lap pilot flies the whole loop of the test level from every spawn spot") {
    const world::Level level = world::make_test_level();
    const std::vector<glm::vec3> lap = world::test_level_lap();
    // Without the first point, because the ship starts next to it.
    const std::vector<glm::vec3> points(lap.begin() + 1, lap.end());
    for (const world::SpawnSpot& spot : level.spawn_spots) {
        const sim::Ship ship{.active = true, .position = spot.position, .orientation = spot.orientation};
        const int ticks = ticks_until_through(ship, level, lap, points);
        CHECK(ticks > 0);
        CHECK(ticks < 20 * sim::kTicksPerSecond);
    }
}

TEST_CASE("the lap pilot finds its way back after a bump has thrown it off the lap") {
    const world::Level level = world::make_test_level();
    const std::vector<glm::vec3> lap = world::test_level_lap();
    std::minstd_rand random(1);
    std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
    int tried = 0;
    while (tried < 200) {
        const std::size_t leg = random() % (lap.size() - 1);
        const float share = 0.5f + 0.5f * unit(random);
        // A ship at full speed glides 11.6 m.
        const glm::vec3 off_lap = 12.0f * glm::vec3{unit(random), unit(random), unit(random)};
        const glm::vec3 position = glm::mix(lap[leg], lap[leg + 1], share) + off_lap;
        if (glm::length(off_lap) > 12.0f || world::depth_inside(level, position) < 0.0f ||
            world::deepest_contact(level, position, sim::kShipRadius)) {
            continue;
        }
        ++tried;
        CAPTURE(position.x);
        CAPTURE(position.y);
        CAPTURE(position.z);
        CHECK(ticks_until_through({.active = true, .position = position}, level, lap, {lap[leg + 1], lap.front()}) > 0);
    }
}
