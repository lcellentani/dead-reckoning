#include "client.h"

#include <optional>

namespace dr::lab {

void send_input(Client& client, float direction, net::Link& link) {
    ++client.tick;
    link.send(write_input({.client_tick = client.tick, .direction = direction}));
}

void receive_snapshots(Client& client, net::Link& link) {
    while (const auto packet = link.receive()) {
        const std::optional<Snapshot> snapshot = read_snapshot(*packet);
        // With jitter, packets overtake each other. Showing an older snapshot would make the dots jump back.
        if (snapshot && snapshot->server_tick > client.snapshot.server_tick) {
            client.snapshot = *snapshot;
        }
    }
}

Dots place_dots(const Client& client) {
    return client.snapshot.dots;
}

}  // namespace dr::lab
