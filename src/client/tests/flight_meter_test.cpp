#include "client/flight_meter.h"

#include <doctest/doctest.h>

#include "client/write_hud.h"
#include "sim/spawn.h"
#include "sim/step.h"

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
    CHECK(meter.glide_metres == doctest::Approx(8.2f).epsilon(0.05));
    CHECK(meter.glide_seconds == doctest::Approx(1.35f).epsilon(0.05));

    // A touch of thrust on the way starts over, and the old measurement stays until the new glide ends.
    const float before = meter.glide_metres;
    fly(state, meter, {0.0f, 0.0f, -1.0f}, 300);
    fly(state, meter, {}, 10);
    fly(state, meter, {1.0f, 0.0f, 0.0f}, 5);
    CHECK(meter.glide_metres == before);
}

TEST_CASE("the velocity marker shows only when it is on and the ship moves") {
    const sim::Ship moving{.active = true, .velocity = {0.0f, 0.0f, -5.0f}};
    const sim::Ship stopped{.active = true, .velocity = {0.0f, 0.0f, -0.4f}};
    const client::PlayerSettings on{.velocity_marker = true};
    CHECK(client::write_hud(moving, {}, {}, on).velocity == moving.velocity);
    CHECK(client::write_hud(moving, {}, {}, {}).velocity == glm::vec3{0.0f});
    CHECK(client::write_hud(stopped, {}, {}, on).velocity == glm::vec3{0.0f});
}
