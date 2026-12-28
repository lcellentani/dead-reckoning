#include "client/flight_meter.h"

#include <doctest/doctest.h>

#include <string>

#include "client/write_hud.h"
#include "sim/spawn.h"
#include "sim/step.h"
#include "world/test_level.h"

using namespace dr;

namespace {

void fly(sim::GameState& state, client::FlightMeter& meter, glm::vec3 move, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        const sim::Input input{.move = move};
        state = sim::step(state, {input}, {});
        client::update(meter, input, state.ships[0], state);
    }
}

}  // namespace

TEST_CASE("the meter measures the glide that the roadmap asks for") {
    sim::GameState state;
    sim::spawn_ship(state, {});
    client::FlightMeter meter;
    fly(state, meter, {0.0f, 0.0f, -1.0f}, 300);
    CHECK(meter.glide_metres == 0.0f);
    fly(state, meter, {}, 120);
    CHECK(meter.glide_metres == doctest::Approx(11.1f).epsilon(0.05));
    CHECK(meter.glide_seconds == doctest::Approx(1.57f).epsilon(0.05));

    // A touch of thrust on the way starts over, and the old measurement stays until the new glide ends.
    const float before = meter.glide_metres;
    fly(state, meter, {0.0f, 0.0f, -1.0f}, 300);
    fly(state, meter, {}, 10);
    fly(state, meter, {1.0f, 0.0f, 0.0f}, 5);
    CHECK(meter.glide_metres == before);
}

TEST_CASE("the velocity marker shows in every direction, fades out as the ship stops, and can be switched off") {
    const auto visible = [](glm::vec3 velocity, bool on) {
        const sim::Ship ship{.active = true, .velocity = velocity};
        return client::write_hud(ship, {}, {}, {.velocity_marker = on}, {}).velocity_marker_opacity;
    };
    CHECK(visible({0.0f, 0.0f, -5.0f}, true) == 1.0f);
    CHECK(visible({5.0f, 0.0f, 0.0f}, true) == 1.0f);
    CHECK(visible({0.0f, 0.0f, 5.0f}, true) == 1.0f);
    CHECK(visible({0.0f, 0.0f, -5.0f}, false) == 0.0f);
    CHECK(visible({0.0f, 0.0f, -1.74f}, true) == doctest::Approx(0.5f));
    CHECK(visible({0.0f, 0.0f, -0.4f}, true) == 0.0f);
}

TEST_CASE("the cell view names the cell the ship is in, and its walls and portals") {
    const world::Level level = world::make_test_level();
    // In the straight tunnel: four walls, and a portal at each end.
    const sim::Ship ship{.active = true, .position = {0.0f, 0.0f, -20.0f}};
    CHECK(client::write_hud(ship, {}, {}, {.cell_view = true}, level).text.find("\ncell 2: 4 walls, 2 portals\n") !=
          std::string::npos);
    CHECK(client::write_hud(ship, {}, {}, {}, level).text.find("walls") == std::string::npos);
}
