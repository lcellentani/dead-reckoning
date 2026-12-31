#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "net/link.h"
#include "net/messages.h"
#include "sim/game_state.h"
#include "sim/input.h"
#include "world/level.h"

// server: the game as it really is. Clients only ever see copies of it.
//
// Owns: the authoritative GameState, the level it is played in, and who is playing: joining, leaving, and noticing that
// somebody is gone.
// Does not own: the rules (`sim`), the clock (whoever runs it calls tick() 60 times a second), or anything visible.
//
// Start reading here, then server.cpp from the bottom up.

namespace dr::server {

struct Player {
    // Index into GameState::ships.
    int ship = 0;
    // The newest input received. It is used again on every tick for which no newer one has arrived.
    sim::Input input;
    // How long ago the last packet came.
    int silent_ticks = 0;
};

// A link, and whoever is at the other end of it.
struct Connection {
    // Not owned. Must outlive the server.
    net::Link* link = nullptr;
    // Nothing while nobody plays over this link.
    std::optional<Player> player{};
    // From the last Join that was let in. It stays when the player goes, so that a late copy of that Join does not
    // bring them back.
    std::optional<std::uint32_t> join_id{};
};

struct Server {
    world::Level level;
    sim::GameState state;
    std::vector<Connection> connections;
    // For every ship, by its index. Sent with every snapshot.
    std::array<net::Departure, sim::kMaxShips> departures{};
};

// From now on, a client at the other end of this link can join.
void add_link(Server& server, net::Link& link);

// Receives everything that has arrived, steps the game once, and sends every player a snapshot.
void tick(Server& server);

}  // namespace dr::server
