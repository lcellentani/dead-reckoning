#pragma once

#include <cstdint>

#include "dots.h"
#include "messages.h"
#include "net/link.h"

namespace dr::lab {

// What the player's computer knows. It cannot look at the Server, only wait for packets.
struct Client {
    // The client_tick of the last input sent.
    std::uint32_t tick = 0;
    // The newest one received. Before the first arrives, the dots stand where every game starts.
    Snapshot snapshot;
};

void send_input(Client& client, float direction, net::Link& link);
void receive_snapshots(Client& client, net::Link& link);

// Where the client draws the dots. For now that is wherever the newest snapshot has them, with no technique to hide
// the lag: the own dot answers a key only after a round trip, and both move only when a packet happens to arrive.
[[nodiscard]] Dots place_dots(const Client& client);

}  // namespace dr::lab
