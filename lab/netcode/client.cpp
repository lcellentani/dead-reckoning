#include "client.h"

#include <optional>

namespace dr::lab {

void send_input(Client& client, float direction, net::Link& link) {
    ++client.tick;
    link.send(write_input({.client_tick = client.tick, .direction = direction}));
}

void predict(Client& client, float direction, const Techniques& techniques) {
    if (!techniques.prediction) {
        // Where prediction starts from when it is switched on.
        client.predicted_own = client.snapshot.dots.own;
        return;
    }
    // Nothing here ever looks at the server's answer. When the server uses other inputs than we did, because one was
    // lost or came too late, the two dots drift apart and stay apart. Reconciliation will correct that.
    client.predicted_own = move_dot(client.predicted_own, direction);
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

Dots place_dots(const Client& client, const Techniques& techniques) {
    Dots dots = client.snapshot.dots;
    if (techniques.prediction) {
        dots.own = client.predicted_own;
    }
    return dots;
}

}  // namespace dr::lab
