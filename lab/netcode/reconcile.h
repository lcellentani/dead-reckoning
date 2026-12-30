#pragma once

#include <span>

#include "messages.h"

namespace dr::lab {

// "Server reconciliation". Prediction runs ahead of the server, on guesses. A snapshot is the truth, but an old one.
//
// Returns where the own dot will be once the server has used every input sent so far, worked out from the truth and not
// from the earlier prediction. The client calls this whenever a newer snapshot has arrived.
//
// Sent inputs: oldest first. They include some that the snapshot already accounts for.
[[nodiscard]] float reconcile(const Snapshot& snapshot, std::span<const Input> sent_inputs);

}  // namespace dr::lab
