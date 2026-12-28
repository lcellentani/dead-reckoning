#pragma once

#include <vector>

#include "net/link.h"
#include "sim/game_state.h"
#include "sim/input.h"
#include "world/level.h"

// server: the game as it really is. Clients only ever see copies of it.
//
// Owns: the authoritative GameState, the level it is played in, and the connected players.
// Does not own: the rules (`sim`), the clock (whoever runs it calls tick() 60 times a second), or anything visible.
//
// Start reading here, then server.cpp. There is not much more to it.

namespace dr::server {

struct Player {
    // Not owned. Must outlive the server.
    net::Link* link = nullptr;
    // Index into GameState::ships.
    int ship = 0;
    // The newest input received. It is used again on every tick for which no newer one has arrived.
    sim::Input input;
};

struct Server {
    world::Level level;
    sim::GameState state;
    std::vector<Player> players;
};

// Gives the player at the other end of the link a ship. Returns false if the server is full.
bool add_player(Server& server, net::Link& link);

// Receives inputs, steps the game once, and sends every player a snapshot.
void tick(Server& server);

}  // namespace dr::server
