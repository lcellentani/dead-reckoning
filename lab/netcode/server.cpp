#include "server.h"

#include <optional>

namespace dr::lab {

namespace {

void receive_inputs(Server& server, net::Link& link) {
    while (const auto packet = link.receive()) {
        const std::optional<Input> input = read_input(*packet);
        // With jitter, packets overtake each other, and an old input must not replace a newer one.
        if (input && input->tick > server.input.tick) {
            server.input = *input;
        }
    }
}

}  // namespace

void tick(Server& server, net::Link& link) {
    receive_inputs(server, link);

    server.dots.own = move_dot(server.dots.own, server.input.direction);
    // The remote player has no link of its own: the lab only shows how it looks from the client's side.
    server.dots.remote = move_dot(server.dots.remote, remote_direction(server.tick));
    ++server.tick;

    link.send(write_snapshot({.tick = server.tick, .dots = server.dots}));
}

}  // namespace dr::lab
