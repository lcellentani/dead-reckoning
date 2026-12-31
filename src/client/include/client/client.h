#pragma once

#include <optional>
#include <vector>

#include "client/flight_meter.h"
#include "client/notices.h"
#include "client/player_settings.h"
#include "client/session.h"
#include "net/link.h"
#include "scene/scene_history.h"
#include "sim/game_state.h"
#include "sim/input.h"
#include "world/level.h"

// client: one player's side of the game.
//
// Owns: the window, the input devices, the player's settings, what this player knows about the game, and turning that
// into a Scene and its Hud.
// From M2 also prediction and interpolation.
// Does not own: the real game state (`server` has it), or drawing (`render` does it).
//
// Only window.h and device_input.h need a screen. The rest also builds on Linux, so it can be tested there.
//
// Start reading here, then client.cpp. From there: session.h, write_scene.h and write_hud.h. Keys and mouse become an
// input in controls.h. Without a player, lap_pilot.h makes the input.

namespace dr::client {

struct Client {
    // The client's own copy, because it cannot reach into the server.
    world::Level level;
    Session session;
    FlightMeter meter;
    std::vector<Notice> notices;
    // What to draw. Empty until the first tick.
    scene::SceneHistory scenes;
};

// The player's own ship in the newest snapshot. Nothing while the client is not in a game.
[[nodiscard]] std::optional<sim::Ship> own_ship(const Client& client);

// One tick has two halves. In between, a server in the same process can answer, and a link without latency then shows
// the result of an input in the same tick.
void send_tick(Client& client, const sim::Input& input, net::Link& link);
void receive_tick(Client& client, const sim::Input& input, const PlayerSettings& settings, net::Link& link);

}  // namespace dr::client
