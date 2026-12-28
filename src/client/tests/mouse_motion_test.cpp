#include "client/mouse_motion.h"

#include <doctest/doctest.h>

#include <cmath>
#include <functional>

#include "client/tick_clock.h"
#include "sim/tick.h"

using namespace dr;

TEST_CASE("a mouse moving at constant speed gives every tick the same motion, at any frame rate") {
    constexpr double kMouseSpeed = 1200.0;  // counts per second
    constexpr double kMotionPerTick = kMouseSpeed * sim::kTickSeconds;

    const std::function<double(int)> frame_seconds_choices[] = {
        [](int) { return 1.0 / 165.0; },
        [](int) { return 1.0 / 144.0; },
        [](int) { return 1.0 / 60.0; },
        [](int) { return 1.0 / 25.0; },
        [](int frame) { return 0.012 + 0.009 * std::sin(frame * 1.7); },
    };
    for (const auto& frame_seconds : frame_seconds_choices) {
        client::TickClock clock;
        client::MouseMotion mouse;
        double moved = 0.0;
        double taken = 0.0;
        for (int frame = 0; frame < 500; ++frame) {
            const double seconds = frame_seconds(frame);
            mouse.this_frame.x += static_cast<float>(kMouseSpeed * seconds);
            moved += kMouseSpeed * seconds;
            const float before = clock.fraction();
            const int ticks_due = clock.advance(seconds);
            const auto motion = client::divide_mouse_motion(mouse, before, ticks_due, clock.fraction());
            mouse = motion.remaining;
            for (int i = 0; i < ticks_due; ++i) {
                const float counts = i == 0 ? motion.first.x : motion.others.x;
                CHECK(counts == doctest::Approx(kMotionPerTick).epsilon(0.001));
                taken += counts;
            }
        }
        // Nothing is lost: what has not been taken yet belongs to the tick that is still under way.
        CHECK(taken + mouse.waiting.x == doctest::Approx(moved).epsilon(0.001));
        CHECK(mouse.waiting.x <= kMotionPerTick * 1.001);
    }
}

TEST_CASE("when the hand stops, the next tick takes all that is left") {
    client::MouseMotion mouse{.this_frame = {10.0f, 0.0f}};
    // The frame ends almost at the end of the second tick.
    mouse = client::divide_mouse_motion(mouse, 0.0f, 1, 0.99f).remaining;
    CHECK(mouse.waiting.x > 4.9f);
    mouse = client::divide_mouse_motion(mouse, 0.99f, 1, 0.98f).remaining;
    CHECK(mouse.waiting.x == 0.0f);
}
