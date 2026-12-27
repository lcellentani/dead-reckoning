#include "sim/step.h"

#include <doctest/doctest.h>

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

#include "sim/spawn.h"
#include "sim/tick.h"
#include "world/level.h"

using namespace dr;

namespace {

sim::GameState one_ship_at_origin() {
    sim::GameState state;
    sim::spawn_ship(state, world::Level{});
    return state;
}

sim::GameState run_ticks(sim::GameState state, const sim::Input& input, int ticks) {
    sim::ShipInputs inputs{};
    inputs[0] = input;
    for (int i = 0; i < ticks; ++i) {
        state = sim::step(state, inputs);
    }
    return state;
}

bool nearly_equal(glm::vec3 a, glm::vec3 b) {
    return glm::distance(a, b) < 1e-3f;
}

}  // namespace

TEST_CASE("one second of ticks at full speed moves a ship forward by its speed") {
    const sim::GameState state = run_ticks(one_ship_at_origin(), {.move = {0.0f, 0.0f, -1.0f}}, sim::kTicksPerSecond);
    CHECK(state.tick == 60);
    CHECK(nearly_equal(state.ships[0].position, {0.0f, 0.0f, -6.0f}));
}

TEST_CASE("a ship turns around its own axes, by the right-hand rule") {
    const sim::GameState yawed = run_ticks(one_ship_at_origin(), {.turn = {0.0f, 1.0f, 0.0f}}, 10);
    const glm::vec3 nose = yawed.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f};
    CHECK(nose.x < -0.1f);

    // After a quarter roll, "nose up" must swing the nose towards the ship's own up, which is now sideways.
    sim::GameState rolled = one_ship_at_origin();
    rolled.ships[0].orientation = glm::angleAxis(glm::half_pi<float>(), glm::vec3{0.0f, 0.0f, 1.0f});
    rolled = run_ticks(rolled, {.turn = {1.0f, 0.0f, 0.0f}}, 10);
    const glm::vec3 rolled_nose = rolled.ships[0].orientation * glm::vec3{0.0f, 0.0f, -1.0f};
    CHECK(rolled_nose.x < -0.1f);
    CHECK(rolled_nose.y == doctest::Approx(0.0f).epsilon(1e-3));
}

TEST_CASE("an input beyond the -1..1 range gives no extra speed") {
    const sim::GameState honest = run_ticks(one_ship_at_origin(), {.move = {1.0f, 0.0f, 0.0f}}, 10);
    const sim::GameState cheating = run_ticks(one_ship_at_origin(), {.move = {50.0f, 0.0f, 0.0f}}, 10);
    CHECK(nearly_equal(honest.ships[0].position, cheating.ships[0].position));
}

TEST_CASE("spawning stops when every slot is taken") {
    sim::GameState state;
    for (int i = 0; i < sim::kMaxShips; ++i) {
        CHECK(sim::spawn_ship(state, world::Level{}) == i);
    }
    CHECK_FALSE(sim::spawn_ship(state, world::Level{}).has_value());
}

TEST_CASE("one second of ticks at full speed under boost effect moves a ship forward by twice its speed") {
    const sim::GameState state =
        run_ticks(one_ship_at_origin(), {.move = {0.0f, 0.0f, -1.0f}, .boost_active = true}, sim::kTicksPerSecond);
    CHECK(state.tick == 60);
    CHECK(nearly_equal(state.ships[0].position, {0.0f, 0.0f, -12.0f}));
}
