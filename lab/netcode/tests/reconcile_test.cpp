#include "reconcile.h"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

#include "lab.h"

using namespace dr;

namespace {

constexpr float kRight = 1.0f;
constexpr float kLeft = -1.0f;
constexpr float kStill = 0.0f;
constexpr float kStep = lab::kDotSpeed / 60.0f;  // metres per tick
constexpr lab::Techniques kPredictingOnly{.prediction = true};
constexpr lab::Techniques kReconciling{.prediction = true, .reconciliation = true};

// Inputs numbered from 1, one for each direction.
std::vector<lab::Input> numbered(const std::vector<float>& directions) {
    std::vector<lab::Input> inputs;
    for (const float direction : directions) {
        inputs.push_back({.client_tick = static_cast<std::uint32_t>(inputs.size() + 1), .direction = direction});
    }
    return inputs;
}

}  // namespace

// Start with this one, then go down the file.
TEST_CASE("reconcile: when the server has used every input, the dot is where the snapshot says") {
    const lab::Snapshot snapshot{.last_used_input = 3, .dots = {.own = 5.0f}};
    CHECK(lab::reconcile(snapshot, numbered({kRight, kRight, kRight})) == 5.0f);
}

TEST_CASE("reconcile: inputs that the server has not used yet still count") {
    const lab::Snapshot snapshot{.last_used_input = 2, .dots = {.own = 5.0f}};
    CHECK(lab::reconcile(snapshot, numbered({kRight, kRight, kRight})) == doctest::Approx(5.0f + 1 * kStep));
    CHECK(lab::reconcile(snapshot, numbered({kRight, kRight, kLeft, kLeft})) == doctest::Approx(5.0f - 2 * kStep));
    CHECK(lab::reconcile(snapshot, numbered({kRight, kRight, kStill, kLeft})) == doctest::Approx(5.0f - 1 * kStep));
}

TEST_CASE("reconcile: the dot stops at the end of the line, as it does on the server") {
    const lab::Snapshot snapshot{.last_used_input = 0, .dots = {.own = lab::kLineLength - 0.5f * kStep}};
    CHECK(lab::reconcile(snapshot, numbered({kRight, kRight, kLeft})) == doctest::Approx(lab::kLineLength - kStep));
}

TEST_CASE("reconciliation changes nothing while the prediction is right") {
    lab::Lab predicting({.latency_seconds = 0.05});
    lab::Lab reconciling({.latency_seconds = 0.05});
    for (int tick = 0; tick < 300; ++tick) {
        const float direction = tick / 20 % 2 == 0 ? kRight : kLeft;
        predicting.tick(direction, kPredictingOnly);
        reconciling.tick(direction, kReconciling);
        REQUIRE(reconciling.latest().client.own == doctest::Approx(predicting.latest().client.own));
    }
}

// The counterpart of "with loss, the predicted dot ends up in the wrong place and stays there".
TEST_CASE("with loss and jitter, reconciliation brings the dot back to where the server has it") {
    lab::Lab lab({.latency_seconds = 0.05, .jitter_seconds = 0.05, .loss = 0.2});
    for (int tick = 0; tick < 240; ++tick) {
        lab.tick(tick / 6 % 2 == 0 ? kRight : kStill, kReconciling);
    }
    for (int tick = 0; tick < 60; ++tick) {
        lab.tick(kStill, kReconciling);
    }
    CHECK(lab.latest().client.own == doctest::Approx(lab.latest().server.own));
}
