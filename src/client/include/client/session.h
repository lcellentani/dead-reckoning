#pragma once

#include <cstdint>
#include <optional>

#include "net/link.h"
#include "net/messages.h"
#include "sim/input.h"

namespace dr::client {

// What this client knows about the game it is in, or is trying to get into.
struct Session {
    // Names this attempt to join. For a real network, start with a random number, so that no two clients use the same.
    std::uint32_t join_id = 1;
    // The tick number of the last input sent. The first one sent is 1, so the server can treat 0 as "none yet".
    std::uint32_t input_tick = 0;
    // The newest one received. Nothing until the server has let us in, and again after it has gone silent.
    std::optional<net::Snapshot> snapshot{};
    // How long ago the last snapshot came. Only counted while there is one.
    int silent_ticks = 0;
    // The server's answer if it did not let us in. The session is over then.
    std::optional<net::Refusal> refusal{};
};

// Stamps the input with the next tick number and sends it. Until the server has let us in, it also asks for that.
void send_input(Session& session, sim::Input input, net::Link& link);

// Call once per tick. After kGoneAfterTicks without a snapshot, the session starts over and joins as a new player.
void receive_snapshots(Session& session, net::Link& link);

// Tells the server that the player quits, so that the ship disappears at once and not after a timeout.
void leave(const Session& session, net::Link& link);

}  // namespace dr::client
