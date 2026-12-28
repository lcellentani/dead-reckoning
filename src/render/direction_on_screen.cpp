#include "direction_on_screen.h"

namespace dr::render {

std::optional<glm::vec2> direction_on_screen(glm::vec3 direction, const glm::mat4& clip_from_world,
                                             glm::vec2 screen_size) {
    // A direction is a point infinitely far away, and those have w = 0. The camera's position then has no effect.
    const glm::vec4 clip = clip_from_world * glm::vec4(direction, 0.0f);
    if (clip.w <= 0.0f) {
        return std::nullopt;
    }
    // Clip space is -1..1 with Y up.
    return screen_size * (0.5f + 0.5f * glm::vec2{clip.x, -clip.y} / clip.w);
}

}  // namespace dr::render
