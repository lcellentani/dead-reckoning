#pragma once

#include <glm/vec2.hpp>

namespace dr::client {

// Mouse motion on its way to the ticks. In counts, the unit the mouse itself reports.
struct MouseMotion {
    // Added up as events arrive.
    glm::vec2 this_frame{0.0f};
    // Moved after the last tick, in an earlier frame. All of it belongs to the next tick.
    glm::vec2 waiting{0.0f};
};

struct DividedMotion {
    // For the first tick that is due, and for each one after it.
    glm::vec2 first{0.0f};
    glm::vec2 others{0.0f};
    // What no tick has taken yet. The next frame's motion is added to this.
    MouseMotion remaining;
};

// Divides this frame's motion over the ticks that are due. Call it once per frame, also when no tick is due.
//
// Motion is collected once per frame, and frames and ticks do not line up: at 165 frames per second a tick covers 2.75
// of them. Giving each tick whatever has been collected so far would hand it two frames' worth or three, so a hand
// moving evenly would turn the ship in jerks. Instead, a tick gets the motion of exactly the time it covers.
//
// The fractions are TickClock::fraction() before and after it was advanced by this frame.
[[nodiscard]] DividedMotion divide_mouse_motion(MouseMotion motion, float fraction_before, int ticks_due,
                                                float fraction_after);

}  // namespace dr::client
