#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "app/game.h"
#include "client/client.h"
#include "net/udp_link.h"
#include "world/level.h"

namespace dr::app {

// One client, playing on a server in another process, maybe on another computer. The other half is
// dedicated_server.cpp.
class RemoteGame : public Game {
public:
    // Does not wait for the server. Until it answers, the Scene says so.
    RemoteGame(const world::Level& level, const std::string& address, std::uint16_t port);
    // Tells the server that this player quits.
    ~RemoteGame() override;

    void tick(const sim::Input& input, const client::PlayerSettings& settings) override;

    // Does nothing. How ships fly is the server's business, and there is no message to ask it for something else.
    void set_flight(const sim::Flight&) override {}

    [[nodiscard]] std::optional<sim::Ship> own_ship() const override { return client::own_ship(client_); }

    [[nodiscard]] const scene::SceneHistory& scenes() const override { return client_.scenes; }

private:
    net::UdpClient udp_;
    client::Client client_;
};

}  // namespace dr::app
