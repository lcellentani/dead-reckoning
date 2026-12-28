#include "client/mouse_motion.h"

namespace dr::client {

MotionPerTick divide_mouse_motion(MouseMotion& motion, float fraction_before, int ticks_due, float fraction_after) {
    MotionPerTick result;
    if (ticks_due == 0) {
        motion.waiting += motion.this_frame;
    } else {
        // This frame, measured in ticks. The first tick had already begun when the frame started.
        const float frame_ticks = static_cast<float>(ticks_due) + fraction_after - fraction_before;
        const glm::vec2 per_tick = motion.this_frame / frame_ticks;
        result.first = motion.waiting + (1.0f - fraction_before) * per_tick;
        result.others = per_tick;
        motion.waiting = fraction_after * per_tick;
    }
    motion.this_frame = glm::vec2{0.0f};
    return result;
}

}  // namespace dr::client
