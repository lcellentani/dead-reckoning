#pragma once

#include <optional>

#include "app/game.h"
#include "client/client.h"
#include "net/fake_link.h"
#include "server/server.h"
#include "world/level.h"

namespace dr::app {

// A server and one client in the same process. They share nothing but the link, so the code is the same as with a real
// network in between.
class LocalGame : public Game {
public:
    LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings);

    // One tick for both sides. The input travels to the server and the new state comes back as a Scene.
    void tick(const sim::Input& input, const client::PlayerSettings& settings = {}) override;

    // Straight in the server's state. A shortcut that works only because the server is in this process. The client
    // still learns the new values from snapshots.
    void set_flight(const sim::Flight& flight) override { server_.state.flight = flight; }

    [[nodiscard]] std::optional<sim::Ship> own_ship() const override { return client::own_ship(client_); }

    [[nodiscard]] const scene::SceneHistory& scenes() const override { return client_.scenes; }

private:
    net::FakeLink link_;
    server::Server server_;
    client::Client client_;
};

}  // namespace dr::app
