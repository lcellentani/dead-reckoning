#include "client/mouse_motion.h"

#include <doctest/doctest.h>

#include <cmath>
#include <functional>

#include "client/tick_clock.h"
#include "sim/tick.h"

using namespace dr;

TEST_CASE("a mouse moving at constant speed gives every tick the same motion, at any frame rate") {
    constexpr double kMouseSpeed = 1200.0;  // pixels per second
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
        glm::vec2 collected{0.0f};
        double moved = 0.0;
        double taken = 0.0;
        for (int frame = 0; frame < 500; ++frame) {
            const double seconds = frame_seconds(frame);
            collected.x += static_cast<float>(kMouseSpeed * seconds);
            moved += kMouseSpeed * seconds;
            for (int ticks_due = clock.advance(seconds); ticks_due > 0; --ticks_due) {
                const glm::vec2 motion = client::take_mouse_motion(collected, ticks_due, clock.fraction());
                CHECK(motion.x == doctest::Approx(kMotionPerTick).epsilon(0.001));
                taken += motion.x;
            }
        }
        // Nothing is lost: what has not been taken yet belongs to the tick that is still under way.
        CHECK(taken + collected.x == doctest::Approx(moved).epsilon(0.001));
        CHECK(collected.x <= kMotionPerTick * 1.001);
    }
}
