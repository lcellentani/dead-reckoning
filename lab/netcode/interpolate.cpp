#include "interpolate.h"

#include <algorithm>

#include "messages.h"

namespace dr::lab {

float interpolate_remote(std::span<const Snapshot> snapshots, double shown_tick) {
    const auto after_it = std::ranges::lower_bound(snapshots, shown_tick, {}, &Snapshot::server_tick);
    if (after_it == snapshots.begin()) {
        return snapshots.front().dots.remote;
    }
    if (after_it == snapshots.end()) {
        return snapshots.back().dots.remote;
    }
    const Snapshot& after = *after_it;
    const Snapshot& before = *(after_it - 1);

    const double before_tick = before.server_tick;
    const double after_tick = after.server_tick;
    const float t = static_cast<float>((shown_tick - before_tick) / (after_tick - before_tick));

    return before.dots.remote + (after.dots.remote - before.dots.remote) * t;
}

}  // namespace dr::lab
