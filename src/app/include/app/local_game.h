#pragma once

#include "client/flight_meter.h"
#include "client/player_settings.h"
#include "client/session.h"
#include "net/fake_link.h"
#include "scene/scene_history.h"
#include "server/server.h"
#include "sim/input.h"
#include "world/level.h"

namespace dr::app {

// A server and one client in the same process. They share nothing but the link, so the code is the same as it will be
// with a real network in between.
class LocalGame {
public:
    LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings);

    // One tick for both sides. The input travels to the server and the new state comes back as a Scene.
    void tick(const sim::Input& input, const client::PlayerSettings& settings = {});

    // Changes how ships fly, straight in the server's state. A shortcut for tuning that works only because the server
    // is in this process. The client still learns the new values from snapshots.
    void set_flight(const sim::Flight& flight) { server_.state.flight = flight; }

    [[nodiscard]] const scene::SceneHistory& scenes() const { return scenes_; }

private:
    net::FakeLink link_;
    server::Server server_;
    client::Session session_;
    // The client has its own copy, because with a real network it cannot reach into the server.
    world::Level client_level_;
    client::FlightMeter meter_;
    scene::SceneHistory scenes_;
};

}  // namespace dr::app
