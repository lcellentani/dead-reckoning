#pragma once

#include <span>

#include "messages.h"

namespace dr::lab {

// "Snapshot interpolation", or "entity interpolation". The client cannot predict the remote dot, because it knows
// nothing of the other player's keys. What it does have is a row of snapshots, each true for its own server_tick.
//
// Returns where the remote dot was at shown_tick. That is a server_tick with a fraction: 10.25 is a quarter of the way
// from tick 10 to tick 11. If there is no snapshot for a tick, the dot moved in a straight line between its neighbours.
//
// Outside the row there is nothing to go by, so the dot stands still at the first or the last position. Moving it on
// would be a guess ("extrapolation"), and a wrong one whenever the other player turns.
//
// Snapshots: at least one, oldest first. Some ticks are missing: lost, or not here yet.
[[nodiscard]] float interpolate_remote(std::span<const Snapshot> snapshots, double shown_tick);

}  // namespace dr::lab
