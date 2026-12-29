// What prediction fixes for the player's own dot, and what it cannot fix by itself.

#include <doctest/doctest.h>

#include <cmath>

#include "lab.h"

using namespace dr;

namespace {

constexpr float kRight = 1.0f;
constexpr float kLeft = -1.0f;
constexpr float kStill = 0.0f;
constexpr float kStep = lab::kDotSpeed / 60.0f;  // metres per tick
constexpr lab::Techniques kPredicting{.prediction = true};
constexpr net::FakeLinkSettings k50Milliseconds{.latency_seconds = 0.05};  // 3 ticks each way

void run(lab::Lab& lab, int ticks, float direction, const lab::Techniques& techniques = kPredicting) {
    for (int tick = 0; tick < ticks; ++tick) {
        lab.tick(direction, techniques);
    }
}

// How far the client draws the own dot to the right of where the server has it.
float own_gap(const lab::Lab& lab) {
    return lab.latest().client.own - lab.latest().server.own;
}

float last_own_step(const lab::Lab& lab) {
    return lab.latest().client.own - lab.previous().client.own;
}

}  // namespace

TEST_CASE("with prediction, the own dot starts and stops in the same tick as the key, whatever the latency") {
    lab::Lab lab(k50Milliseconds);
    run(lab, 30, kStill);
    run(lab, 1, kRight);
    CHECK(last_own_step(lab) == doctest::Approx(kStep).epsilon(0.001));
    run(lab, 20, kRight);
    run(lab, 1, kStill);
    CHECK(last_own_step(lab) == 0.0f);
}

TEST_CASE("the predicted dot is ahead of the server by one way's latency, and the server catches up after it stops") {
    lab::Lab lab(k50Milliseconds);
    run(lab, 30, kRight);
    CHECK(own_gap(lab) == doctest::Approx(3 * kStep).epsilon(0.001));
    run(lab, 2, kStill);
    CHECK(own_gap(lab) == doctest::Approx(1 * kStep).epsilon(0.001));
    run(lab, 1, kStill);
    CHECK(own_gap(lab) == doctest::Approx(0.0f));
}

TEST_CASE("prediction does nothing for the remote dot") {
    lab::Lab with(k50Milliseconds);
    lab::Lab without(k50Milliseconds);
    for (int tick = 0; tick < 300; ++tick) {
        run(with, 1, kRight);
        run(without, 1, kRight, {});
        REQUIRE(with.latest().client.remote == without.latest().client.remote);
    }
}

// This is the problem that reconciliation solves.
TEST_CASE("with loss, the predicted dot ends up in the wrong place and stays there") {
    lab::Lab lab({.latency_seconds = 0.05, .loss = 0.2});
    for (int tap = 0; tap < 10; ++tap) {
        run(lab, 6, kRight);
        run(lab, 6, kStill);
        run(lab, 6, kLeft);
        run(lab, 6, kStill);
    }
    // Long enough for everything still on its way to arrive.
    run(lab, 60, kStill);
    const float gap = own_gap(lab);
    CHECK(std::abs(gap) > 0.9f * kStep);
    run(lab, 300, kStill);
    CHECK(own_gap(lab) == gap);
}

TEST_CASE("switching prediction on starts from where the dot is drawn, and off goes back to the snapshot") {
    lab::Lab lab(k50Milliseconds);
    run(lab, 60, kRight, {});
    run(lab, 30, kStill, {});
    run(lab, 1, kStill);
    CHECK(last_own_step(lab) == 0.0f);

    run(lab, 10, kRight);
    CHECK(own_gap(lab) > 0.0f);
    run(lab, 1, kRight, {});
    CHECK(own_gap(lab) == doctest::Approx(-3 * kStep).epsilon(0.001));
}
