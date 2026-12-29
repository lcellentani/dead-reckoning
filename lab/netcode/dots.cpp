#include "dots.h"

#include <algorithm>
#include <glm/common.hpp>

#include "sim/tick.h"

namespace dr::lab {

float move_dot(float position, float direction) {
    const float distance = direction * kDotSpeed * static_cast<float>(sim::kTickSeconds);
    return std::clamp(position + distance, 0.0f, kLineLength);
}

Dots blend(const Dots& previous, const Dots& latest, float fraction) {
    return {.own = glm::mix(previous.own, latest.own, fraction),
            .remote = glm::mix(previous.remote, latest.remote, fraction)};
}

}  // namespace dr::lab
