#include "remote_player.h"

namespace dr::lab {

float remote_direction(std::uint32_t server_tick) {
    constexpr std::uint32_t kRunTicks = 90;
    constexpr std::uint32_t kRestTicks = 30;
    constexpr std::uint32_t kOneWay = kRunTicks + kRestTicks;

    if (server_tick % kOneWay >= kRunTicks) {
        return 0.0f;
    }
    return server_tick / kOneWay % 2 == 0 ? 1.0f : -1.0f;
}

}  // namespace dr::lab
