#include "server/server.h"

#include <cstddef>
#include <optional>

#include "net/messages.h"
#include "sim/spawn.h"
#include "sim/step.h"

namespace dr::server {

namespace {

void receive_inputs(Player& player) {
    while (const auto packet = player.link->receive()) {
        const std::optional<sim::Input> input = net::read_input(*packet);
        // Packets can overtake each other, and an old input must not replace a newer one.
        if (input && input->tick > player.input.tick) {
            player.input = *input;
        }
    }
}

}  // namespace

bool add_player(Server& server, const world::Level& level, net::Link& link) {
    const std::optional<int> ship = sim::spawn_ship(server.state, level);
    if (!ship) {
        return false;
    }
    server.players.push_back({.link = &link, .ship = *ship, .input = {}});
    return true;
}

void tick(Server& server) {
    sim::ShipInputs inputs{};
    for (Player& player : server.players) {
        receive_inputs(player);
        inputs[static_cast<std::size_t>(player.ship)] = player.input;
    }

    server.state = sim::step(server.state, inputs);

    for (const Player& player : server.players) {
        player.link->send(net::write_snapshot({.state = server.state, .own_ship = player.ship}));
    }
}

}  // namespace dr::server
