#include "server/server.h"

#include <cstddef>

#include "sim/spawn.h"
#include "sim/step.h"
#include "sim/tick.h"

namespace dr::server {

namespace {

// After this long without a packet, the server lets go of the player's keys. Until then it takes the silence for a few
// lost packets, and holds the keys as they were.
constexpr int kLetGoAfterTicks = sim::kTicksPerSecond / 4;

void remove_player(Server& server, Connection& connection, net::Departure departure) {
    sim::remove_ship(server.state, connection.player->ship);
    server.departures[static_cast<std::size_t>(connection.player->ship)] = departure;
    connection.player.reset();
}

void handle_join(Server& server, Connection& connection, const net::Join& join) {
    if (join.version != net::game_version()) {
        connection.link->send(net::write_refusal({.reason = net::Refusal::Reason::DifferentVersion}));
        return;
    }
    // The client asks again every tick until it hears from us, so most Joins are copies of one already dealt with.
    if (join.id == connection.join_id) {
        return;
    }
    // The same link, but another attempt: the client gave up on us and starts over.
    if (connection.player) {
        remove_player(server, connection, net::Departure::LostConnection);
    }
    const std::optional<int> ship = sim::spawn_ship(server.state, server.level);
    if (!ship) {
        connection.link->send(net::write_refusal({.reason = net::Refusal::Reason::ServerFull}));
        return;
    }
    server.departures[static_cast<std::size_t>(*ship)] = net::Departure::None;
    connection.player = Player{.ship = *ship, .input = {}};
    connection.join_id = join.id;
}

void handle_input(Player& player, const sim::Input& input) {
    player.silent_ticks = 0;
    // Packets can overtake each other, and an old input must not replace a newer one.
    if (input.tick > player.input.tick) {
        player.input = input;
    }
}

void receive_packets(Server& server, Connection& connection) {
    if (connection.player) {
        ++connection.player->silent_ticks;
    }
    while (const auto packet = connection.link->receive()) {
        if (const auto join = net::read_join(*packet)) {
            handle_join(server, connection, *join);
        } else if (!connection.player) {
            // Nobody plays here, or not any more. Only a Join can change that.
        } else if (const auto input = net::read_input(*packet)) {
            handle_input(*connection.player, *input);
        } else if (const auto leave = net::read_leave(*packet); leave && leave->join_id == connection.join_id) {
            remove_player(server, connection, net::Departure::Left);
        }
    }
    if (connection.player && connection.player->silent_ticks >= net::kGoneAfterTicks) {
        remove_player(server, connection, net::Departure::LostConnection);
    }
}

sim::Input input_to_use(const Player& player) {
    sim::Input input = player.input;
    if (player.silent_ticks >= kLetGoAfterTicks) {
        // The ship glides to a stop and stays in the game, so pulling the cable is no way out of a fight. Auto-level is
        // a setting and not a key, so it stays as it was.
        input.move = {};
        input.turn = {};
    }
    return input;
}

}  // namespace

void add_link(Server& server, net::Link& link) {
    server.connections.push_back({.link = &link});
}

void tick(Server& server) {
    for (Connection& connection : server.connections) {
        receive_packets(server, connection);
    }

    sim::ShipInputs inputs{};
    for (const Connection& connection : server.connections) {
        if (connection.player) {
            inputs[static_cast<std::size_t>(connection.player->ship)] = input_to_use(*connection.player);
        }
    }
    server.state = sim::step(server.state, inputs, server.level);

    for (const Connection& connection : server.connections) {
        if (connection.player) {
            connection.link->send(net::write_snapshot(
                {.state = server.state, .own_ship = connection.player->ship, .departures = server.departures}));
        }
    }
}

}  // namespace dr::server
