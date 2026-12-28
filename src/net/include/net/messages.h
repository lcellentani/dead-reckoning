#pragma once

#include <optional>

#include "net/link.h"
#include "sim/game_state.h"
#include "sim/input.h"

namespace dr::net {

// Client to server, once per tick: the player's Input.
//
// Only the newest one is sent, so a lost packet means the server repeats the input before it. From M2 the last few
// are sent every time, so that the client can count on each one being used.
Packet write_input(const sim::Input& input);

// Server to client, once per tick: the whole game state.
//
// Every snapshot is complete, so a lost one needs no resend: the next replaces it. The usual next step is to send only
// what changed since a snapshot the client has confirmed ("delta compression"). At eight ships it is not worth it.
struct Snapshot {
    sim::GameState state;
    // The index of the receiving player's own ship.
    int own_ship = 0;

    bool operator==(const Snapshot&) const = default;
};

Packet write_snapshot(const Snapshot& snapshot);

// Both return nothing for a packet that is damaged, cut short, or a different message.
std::optional<sim::Input> read_input(const Packet& packet);
std::optional<Snapshot> read_snapshot(const Packet& packet);

}  // namespace dr::net
