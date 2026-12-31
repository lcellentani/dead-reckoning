#include "client/notices.h"

#include <cstddef>

#include "sim/tick.h"

namespace dr::client {

void update(std::vector<Notice>& notices, const std::optional<net::Snapshot>& before,
            const std::optional<net::Snapshot>& after) {
    constexpr int kShownTicks = 5 * sim::kTicksPerSecond;

    std::erase_if(notices, [](Notice& notice) { return --notice.ticks_left <= 0; });
    if (!before || !after) {
        return;
    }
    for (std::size_t ship = 0; ship < before->state.ships.size(); ++ship) {
        if (before->state.ships[ship].active && !after->state.ships[ship].active) {
            // People count from 1.
            const std::string player = "Player " + std::to_string(ship + 1);
            const bool left = after->departures[ship] == net::Departure::Left;
            notices.push_back({.text = player + (left ? " left" : " lost connection"), .ticks_left = kShownTicks});
        }
    }
}

}  // namespace dr::client
