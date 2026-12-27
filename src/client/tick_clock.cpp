#include "client/tick_clock.h"

#include <algorithm>

#include "sim/tick.h"

namespace dr::client {

namespace {

// After a longer pause, such as a breakpoint or a dragged window, the game skips the rest instead of catching up.
// Without a limit, ticks that take longer than real time would make each frame longer than the one before, for ever.
constexpr double kMaxFrameSeconds = 0.25;

}  // namespace

int TickClock::advance(double frame_seconds) {
    unspent_seconds_ += std::min(frame_seconds, kMaxFrameSeconds);
    const int ticks = static_cast<int>(unspent_seconds_ / sim::kTickSeconds);
    // Rounding can leave this a hair below zero.
    unspent_seconds_ = std::max(0.0, unspent_seconds_ - ticks * sim::kTickSeconds);
    return ticks;
}

float TickClock::fraction() const {
    return static_cast<float>(unspent_seconds_ / sim::kTickSeconds);
}

}  // namespace dr::client
