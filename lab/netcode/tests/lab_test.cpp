// What a player sees when nothing hides the lag. These are the problems that the later pieces of the lab solve.

#include "lab.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "remote_player.h"

using namespace dr;

namespace {

constexpr float kRight = 1.0f;
constexpr float kStill = 0.0f;
constexpr float kStep = lab::kDotSpeed / 60.0f;  // metres per tick

// The first tick, counted from 1, after which the value has changed. 0 if it never does.
struct FirstMoves {
    int server = 0;
    int client = 0;
};

FirstMoves first_changes(lab::Lab& lab, float direction) {
    FirstMoves first;
    const auto moved = [](float before, float after) { return after != before; };
    // Whether the dot moves before the key changes: a change is the opposite of that.
    const bool was_moving = moved(lab.previous().client.own, lab.latest().client.own);
    for (int tick = 1; tick <= 30; ++tick) {
        lab.tick(direction);
        if (first.server == 0 && moved(lab.previous().server.own, lab.latest().server.own) != was_moving) {
            first.server = tick;
        }
        if (first.client == 0 && moved(lab.previous().client.own, lab.latest().client.own) != was_moving) {
            first.client = tick;
        }
    }
    return first;
}

// How far the client's remote dot moves on each tick of its first run to the right, once snapshots arrive.
std::vector<float> remote_steps(const net::FakeLinkSettings& link) {
    lab::Lab lab(link);
    std::vector<float> steps;
    for (int tick = 0; tick < 80; ++tick) {
        lab.tick(kStill);
        if (tick >= 20) {
            steps.push_back(lab.latest().client.remote - lab.previous().client.remote);
        }
    }
    return steps;
}

}  // namespace

TEST_CASE("without lag, the client draws both dots where the server has them") {
    lab::Lab lab({});
    for (int tick = 0; tick < 300; ++tick) {
        lab.tick(tick < 60 ? kRight : kStill);
        REQUIRE(lab.latest().client == lab.latest().server);
    }
}

TEST_CASE("at 50 ms each way, a key moves the server's dot after 3 ticks and the drawn one after 6") {
    lab::Lab lab({.latency_seconds = 0.05});
    for (int tick = 0; tick < 30; ++tick) {
        lab.tick(kStill);
    }
    // The first tick with the key held already counts as 1, so an answer without lag would come on tick 1.
    const FirstMoves pressed = first_changes(lab, kRight);
    CHECK(pressed.server == 1 + 3);
    CHECK(pressed.client == 1 + 6);

    // Letting go is just as late: the dot runs on for 100 ms.
    const FirstMoves released = first_changes(lab, kStill);
    CHECK(released.server == 1 + 3);
    CHECK(released.client == 1 + 6);
}

TEST_CASE("steady latency alone does not make motion uneven") {
    for (const float step : remote_steps({.latency_seconds = 0.05})) {
        CHECK(step == doctest::Approx(kStep).epsilon(0.001));
    }
}

TEST_CASE("with jitter or loss, a dot stands still on some ticks, then jumps to catch up, but never goes back") {
    for (const net::FakeLinkSettings& link : {net::FakeLinkSettings{.latency_seconds = 0.05, .jitter_seconds = 0.05},
                                              net::FakeLinkSettings{.latency_seconds = 0.05, .loss = 0.2}}) {
        const std::vector<float> steps = remote_steps(link);
        CHECK(std::ranges::min(steps) == 0.0f);
        CHECK(std::ranges::max(steps) > 1.9f * kStep);
    }
}

TEST_CASE("when the server misses inputs, it keeps moving the dot as the last one said") {
    lab::Lab lab({.loss = 0.5});
    // Long enough for at least one input with the key held to get through.
    for (int tick = 0; tick < 10; ++tick) {
        lab.tick(kRight);
    }
    for (int tick = 0; tick < 50; ++tick) {
        lab.tick(kRight);
        CHECK(lab.latest().server.own - lab.previous().server.own == doctest::Approx(kStep).epsilon(0.001));
    }
}

TEST_CASE("the remote player stays on the line and comes back to where it started") {
    float position = lab::Dots{}.remote;
    float leftmost = position;
    float rightmost = position;
    for (std::uint32_t tick = 0; tick < 240; ++tick) {
        position = lab::move_dot(position, lab::remote_direction(tick));
        leftmost = std::min(leftmost, position);
        rightmost = std::max(rightmost, position);
    }
    CHECK(position == doctest::Approx(lab::Dots{}.remote));
    CHECK(leftmost > 0.0f);
    CHECK(rightmost < lab::kLineLength);
}
