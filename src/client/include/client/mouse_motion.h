#pragma once

#include <glm/vec2.hpp>

namespace dr::client {

// Takes the part of the collected mouse motion that belongs to the next tick, and leaves the rest for later ticks.
//
// Motion is collected once per frame, and frames and ticks do not line up: at 165 frames per second a tick covers 2.75
// of them. Giving each tick whatever has been collected so far would hand it two frames' worth or three, so a hand
// moving evenly would turn the ship in jerks. Instead, each tick gets the share that matches its length.
//
// `ticks_due` is how many ticks are still to run in this frame, including this one. `fraction` is
// TickClock::fraction(). Together they say how much time, in ticks, the collected motion covers.
glm::vec2 take_mouse_motion(glm::vec2& collected, int ticks_due, float fraction);

}  // namespace dr::client
