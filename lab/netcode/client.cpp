#include "client.h"

#include <optional>

#include "reconcile.h"

namespace dr::lab {

void send_input(Client& client, float direction, net::Link& link) {
    // Four seconds. Far longer than the slowest round trip that the sliders allow.
    constexpr std::size_t kMaxSentInputs = 240;

    ++client.tick;
    const Input input{.client_tick = client.tick, .direction = direction};
    link.send(write_input(input));

    client.sent_inputs.push_back(input);
    if (client.sent_inputs.size() > kMaxSentInputs) {
        client.sent_inputs.erase(client.sent_inputs.begin());
    }
}

void predict(Client& client, float direction, const Techniques& techniques) {
    if (!techniques.prediction) {
        // Where prediction starts from when it is switched on.
        client.predicted_own = client.snapshot.dots.own;
        return;
    }
    // Nothing here ever looks at the server's answer. When the server uses other inputs than we did, because one was
    // lost or came too late, the two dots drift apart. Without reconciliation they stay apart.
    client.predicted_own = move_dot(client.predicted_own, direction);
}

void receive_snapshots(Client& client, net::Link& link, const Techniques& techniques) {
    bool received = false;
    while (const auto packet = link.receive()) {
        const std::optional<Snapshot> snapshot = read_snapshot(*packet);
        // With jitter, packets overtake each other. Showing an older snapshot would make the dots jump back.
        if (snapshot && snapshot->server_tick > client.snapshot.server_tick) {
            client.snapshot = *snapshot;
            received = true;
        }
    }
    if (received && techniques.prediction && techniques.reconciliation) {
        client.predicted_own = reconcile(client.snapshot, client.sent_inputs);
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
