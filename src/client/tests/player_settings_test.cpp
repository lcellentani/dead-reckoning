#include "client/player_settings.h"

#include <doctest/doctest.h>

using namespace dr;
using client::Adjustment;

TEST_CASE("every tuning key changes its own value, and one key restores the defaults") {
    sim::Flight flight;
    client::PlayerSettings settings;
    for (const Adjustment adjustment : {Adjustment::TopSpeedUp, Adjustment::DragDown, Adjustment::MouseYawUp,
                                        Adjustment::MousePitchDown, Adjustment::ToggleAutoLevel}) {
        client::adjust(adjustment, flight, settings);
    }
    CHECK(flight.top_speed == doctest::Approx(sim::Flight{}.top_speed + 1.0f));
    CHECK(flight.drag == doctest::Approx(sim::Flight{}.drag - 0.1f));
    CHECK(settings.mouse_yaw > client::PlayerSettings{}.mouse_yaw);
    CHECK(settings.mouse_pitch < client::PlayerSettings{}.mouse_pitch);

    client::adjust(Adjustment::RestoreDefaults, flight, settings);
    CHECK(flight == sim::Flight{});
    CHECK(settings.mouse_yaw == client::PlayerSettings{}.mouse_yaw);
    CHECK(settings.mouse_pitch == client::PlayerSettings{}.mouse_pitch);
    // A switch is not a value to tune.
    CHECK(settings.auto_level);
}

TEST_CASE("drag and top speed stay above zero however often the key is pressed") {
    sim::Flight flight;
    client::PlayerSettings settings;
    for (int i = 0; i < 200; ++i) {
        client::adjust(Adjustment::DragDown, flight, settings);
        client::adjust(Adjustment::TopSpeedDown, flight, settings);
    }
    CHECK(flight.drag >= 0.5f);
    CHECK(flight.top_speed >= 1.0f);
}
