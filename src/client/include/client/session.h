#pragma once

#include <cstdint>
#include <optional>

#include "net/link.h"
#include "net/messages.h"
#include "sim/input.h"

namespace dr::client {

// What this client knows about the game it has joined.
struct Session {
    // The tick number of the last input sent. The first one sent is 1, so the server can treat 0 as "none yet".
    std::uint32_t input_tick = 0;
    // The newest one received. Nothing until the first arrives.
    std::optional<net::Snapshot> snapshot;
};

// Stamps the input with the next tick number and sends it.
void send_input(Session& session, sim::Input input, net::Link& link);

void receive_snapshots(Session& session, net::Link& link);

}  // namespace dr::client
