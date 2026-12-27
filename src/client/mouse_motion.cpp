#include "client/mouse_motion.h"

namespace dr::client {

glm::vec2 take_mouse_motion(glm::vec2& collected, int ticks_due, float fraction) {
    const float ticks_covered = static_cast<float>(ticks_due) + fraction;
    const glm::vec2 taken = collected / ticks_covered;
    collected -= taken;
    return taken;
}

}  // namespace dr::client
