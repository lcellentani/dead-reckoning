#include "client/mouse_motion.h"

namespace dr::client {

DividedMotion divide_mouse_motion(MouseMotion motion, float fraction_before, int ticks_due, float fraction_after) {
    DividedMotion result;
    if (ticks_due == 0) {
        result.remaining.waiting = motion.waiting + motion.this_frame;
    } else {
        // This frame, measured in ticks. The first tick had already begun when the frame started.
        const float frame_ticks = static_cast<float>(ticks_due) + fraction_after - fraction_before;
        const glm::vec2 per_tick = motion.this_frame / frame_ticks;
        result.first = motion.waiting + (1.0f - fraction_before) * per_tick;
        result.others = per_tick;
        result.remaining.waiting = fraction_after * per_tick;
    }
    return result;
}

}  // namespace dr::client
