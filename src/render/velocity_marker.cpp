#include "velocity_marker.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <limits>

namespace dr::render {

namespace {

// How far from the edge of the screen the marker stays, in pixels.
constexpr float kMargin = 40.0f;

}  // namespace

MarkerPlace place_velocity_marker(glm::vec3 direction, const glm::mat4& clip_from_world, glm::vec2 screen_size) {
    const glm::vec2 center = 0.5f * screen_size;
    const glm::vec2 limit = center - kMargin;

    // A direction is a point infinitely far away, and those have w = 0. The camera's position then has no effect.
    const glm::vec4 clip = clip_from_world * glm::vec4(glm::normalize(direction), 0.0f);
    // In pixels, but not yet divided by the distance ahead, which is clip.w. Clip space has Y up and the screen down.
    glm::vec2 across = center * glm::vec2{clip.x, -clip.y};

    if (clip.w > 0.0f) {
        const glm::vec2 offset = across / clip.w;
        if (std::abs(offset.x) <= limit.x && std::abs(offset.y) <= limit.y) {
            return {.point = center + offset, .outwards = glm::vec2{0.0f}};
        }
    } else {
        // Straight back has no side of its own, and the marker would flicker between all of them. Pulling it down a
        // little gives it one: the bottom of the screen.
        across.y += 0.2f * -clip.w * center.y;
    }

    // From the middle towards it, as far as the edge.
    const float length = glm::length(across);
    const glm::vec2 outwards = length > 0.0f ? across / length : glm::vec2{0.0f, 1.0f};
    constexpr float kNever = std::numeric_limits<float>::infinity();
    const float to_side = outwards.x != 0.0f ? limit.x / std::abs(outwards.x) : kNever;
    const float to_top = outwards.y != 0.0f ? limit.y / std::abs(outwards.y) : kNever;
    return {.point = center + std::min(to_side, to_top) * outwards, .outwards = outwards};
}

}  // namespace dr::render
