#include "interpolate.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <vector>

#include "lab.h"

using namespace dr;

namespace {

constexpr float kStill = 0.0f;
constexpr float kRight = 1.0f;
constexpr float kStep = lab::kDotSpeed / 60.0f;  // metres per tick
constexpr net::FakeLinkSettings kBadLink{.latency_seconds = 0.05, .jitter_seconds = 0.05, .loss = 0.2};

lab::Snapshot remote_at(std::uint32_t server_tick, float position) {
    return {.server_tick = server_tick, .dots = {.remote = position}};
}

}  // namespace

// Start with this one, then go down the file.
TEST_CASE("interpolate: on the tick of a snapshot, the dot is where that snapshot says") {
    const std::vector<lab::Snapshot> snapshots{remote_at(10, 5.0f), remote_at(11, 6.0f), remote_at(12, 8.0f)};
    CHECK(lab::interpolate_remote(snapshots, 10.0) == doctest::Approx(5.0f));
    CHECK(lab::interpolate_remote(snapshots, 11.0) == doctest::Approx(6.0f));
    CHECK(lab::interpolate_remote(snapshots, 12.0) == doctest::Approx(8.0f));
}

TEST_CASE("interpolate: between two snapshots, the dot is part of the way from one to the other") {
    const std::vector<lab::Snapshot> snapshots{remote_at(10, 5.0f), remote_at(11, 6.0f), remote_at(12, 8.0f)};
    CHECK(lab::interpolate_remote(snapshots, 10.25) == doctest::Approx(5.25f));
    CHECK(lab::interpolate_remote(snapshots, 11.5) == doctest::Approx(7.0f));
}

TEST_CASE("interpolate: when snapshots are missing, the dot takes the whole gap to cross it") {
    const std::vector<lab::Snapshot> snapshots{remote_at(10, 5.0f), remote_at(14, 7.0f), remote_at(15, 7.0f)};
    CHECK(lab::interpolate_remote(snapshots, 11.0) == doctest::Approx(5.5f));
    CHECK(lab::interpolate_remote(snapshots, 13.0) == doctest::Approx(6.5f));
}

TEST_CASE("interpolate: outside the snapshots, the dot stands still at the nearest one") {
    const std::vector<lab::Snapshot> snapshots{remote_at(10, 5.0f), remote_at(11, 6.0f)};
    CHECK(lab::interpolate_remote(snapshots, -3.0) == 5.0f);
    CHECK(lab::interpolate_remote(snapshots, 9.5) == 5.0f);
    CHECK(lab::interpolate_remote(snapshots, 11.5) == 6.0f);
    CHECK(lab::interpolate_remote(std::vector{remote_at(10, 5.0f)}, 10.0) == 5.0f);
}

// The counterpart of "with jitter or loss, a dot stands still on some ticks, then jumps to catch up".
TEST_CASE("with jitter and loss, interpolation keeps the remote dot moving at an even speed") {
    lab::Lab lab(kBadLink);
    std::vector<float> steps;
    for (int tick = 0; tick < 80; ++tick) {
        lab.tick(kStill, {.interpolation = true});
        // The remote player runs to the right from tick 0 to 90.
        if (tick >= 20) {
            steps.push_back(lab.latest().client.remote - lab.previous().client.remote);
        }
    }
    CHECK(std::ranges::min(steps) > 0.8f * kStep);
    CHECK(std::ranges::max(steps) < 1.2f * kStep);
}

// The price of the even motion. At 50 ms, the newest snapshot is already 3 ticks old.
TEST_CASE("interpolation shows the remote dot later still, by the interpolation delay") {
    lab::Lab with({.latency_seconds = 0.05});
    lab::Lab without({.latency_seconds = 0.05});
    for (int tick = 0; tick < 80; ++tick) {
        with.tick(kStill, {.interpolation = true});
        without.tick(kStill);
    }
    const auto ticks_behind = [](const lab::Lab& lab) {
        return (lab.latest().server.remote - lab.latest().client.remote) / kStep;
    };
    CHECK(ticks_behind(without) == doctest::Approx(3.0).epsilon(0.001));
    CHECK(ticks_behind(with) == doctest::Approx(3.0 + lab::Client::kInterpolationDelay).epsilon(0.001));
}

TEST_CASE("interpolation does nothing for the own dot") {
    lab::Lab with(kBadLink);
    lab::Lab without(kBadLink);
    for (int tick = 0; tick < 300; ++tick) {
        with.tick(kRight, {.prediction = true, .reconciliation = true, .interpolation = true});
        without.tick(kRight, {.prediction = true, .reconciliation = true});
        REQUIRE(with.latest().client.own == without.latest().client.own);
    }
}
