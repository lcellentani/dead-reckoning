#include "dots.h"

#include <algorithm>
#include <glm/common.hpp>

#include "sim/tick.h"

namespace dr::lab {

float move_dot(float position, float direction) {
    const float distance = direction * kDotSpeed * static_cast<float>(sim::kTickSeconds);
    return std::clamp(position + distance, 0.0f, kLineLength);
}

float remote_direction(std::uint32_t tick) {
    constexpr std::uint32_t kRunTicks = 90;
    constexpr std::uint32_t kRestTicks = 30;
    constexpr std::uint32_t kOneWay = kRunTicks + kRestTicks;

    if (tick % kOneWay >= kRunTicks) {
        return 0.0f;
    }
    return tick / kOneWay % 2 == 0 ? 1.0f : -1.0f;
}

Dots blend(const Dots& previous, const Dots& latest, float fraction) {
    return {.own = glm::mix(previous.own, latest.own, fraction),
            .remote = glm::mix(previous.remote, latest.remote, fraction)};
}

}  // namespace dr::lab
