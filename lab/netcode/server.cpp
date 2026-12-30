#include "server.h"

#include <optional>

#include "remote_player.h"

namespace dr::lab {

namespace {

void receive_inputs(Server& server, net::Link& link) {
    while (const auto packet = link.receive()) {
        const std::optional<Input> input = read_input(*packet);
        // With jitter, packets overtake each other, and an old input must not replace a newer one.
        if (input && input->client_tick > server.input.client_tick) {
            server.input = *input;
        }
    }
}

}  // namespace

void tick(Server& server, net::Link& link) {
    receive_inputs(server, link);

    // If the server misses an input, server.input is still the one before, so the dot keeps doing what it did. That is
    // a guess: a key held on the last tick is probably still held. The server never waits for the missing one.
    server.dots.own = move_dot(server.dots.own, server.input.direction);
    // The remote player has no link of its own: the lab only shows how it looks from the client's side.
    server.dots.remote = move_dot(server.dots.remote, remote_direction(server.tick));
    ++server.tick;

    link.send(
        write_snapshot({.server_tick = server.tick, .last_used_input = server.input.client_tick, .dots = server.dots}));
}

}  // namespace dr::lab
