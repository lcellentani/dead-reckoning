#pragma once

namespace dr::client {

// Turns frames of any length into ticks of exactly 1/60 s. ("Fix Your Timestep" by Glenn Fiedler explains why.)
//
// Time that does not fill a whole tick is carried over to the next frame.
class TickClock {
public:
    // Adds one frame's time and returns how many ticks to run now: often 0 or 1, more after a slow frame.
    int advance(double frame_seconds);

    // How far we are from the last tick to the next one, 0..1. This is the fraction scene::blend() needs.
    [[nodiscard]] float fraction() const;

private:
    double unspent_seconds_ = 0.0;
};

}  // namespace dr::client
