#include "client/tick_clock.h"

#include <doctest/doctest.h>

#include <initializer_list>

using namespace dr;

TEST_CASE("the number of ticks follows elapsed time, not the number of frames") {
    for (const int frames_per_second : {30, 60, 144, 1000}) {
        CAPTURE(frames_per_second);
        client::TickClock clock;
        int ticks = 0;
        for (int i = 0; i < 10 * frames_per_second; ++i) {
            ticks += clock.advance(1.0 / frames_per_second);
            CHECK(clock.fraction() >= 0.0f);
            CHECK(clock.fraction() <= 1.0f);
        }
        // Rounding may leave the very last tick unfinished.
        CHECK(ticks >= 599);
        CHECK(ticks <= 600);
    }
}

TEST_CASE("a long pause is skipped, not caught up with") {
    client::TickClock clock;
    CHECK(clock.advance(60.0) <= 15);
}
