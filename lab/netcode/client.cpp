#include "client.h"

#include <algorithm>
#include <optional>

#include "interpolate.h"
#include "reconcile.h"

namespace dr::lab {

namespace {

// Also takes a snapshot that was overtaken by a newer one: it still fills a gap that the remote dot has yet to cross.
void remember_snapshot(Client& client, const Snapshot& snapshot) {
    // One second. Longer than the interpolation delay and the largest jitter that the sliders allow together.
    constexpr std::size_t kMaxRecentSnapshots = 60;

    std::vector<Snapshot>& recent = client.recent_snapshots;
    recent.insert(std::ranges::upper_bound(recent, snapshot.server_tick, {}, &Snapshot::server_tick), snapshot);
    if (recent.size() > kMaxRecentSnapshots) {
        recent.erase(recent.begin());
    }
}

}  // namespace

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
        if (!snapshot) {
            continue;
        }
        remember_snapshot(client, *snapshot);
        // With jitter, packets overtake each other. Showing an older snapshot would make the dots jump back.
        if (snapshot->server_tick > client.snapshot.server_tick) {
            client.snapshot = *snapshot;
            received = true;
        }
    }
    if (received && techniques.prediction && techniques.reconciliation) {
        client.predicted_own = reconcile(client.snapshot, client.sent_inputs);
    }
}

void advance_shown_tick(Client& client) {
    // How much of the error to correct per tick. Small, so that the change of speed is too slight to see.
    constexpr double kCorrection = 0.02;

    if (client.snapshot.server_tick == 0) {
        return;  // Nothing has arrived, so the server's clock is still unknown.
    }
    // Always staying exactly the delay behind the newest snapshot would not do: that one arrives unevenly, and the dot
    // would stutter as before. So this clock runs by itself, and is only drawn towards that point. It follows slowly
    // when the latency changes.
    client.shown_tick += 1.0;
    const double wanted = client.snapshot.server_tick - Client::kInterpolationDelay;
    client.shown_tick += kCorrection * (wanted - client.shown_tick);
}

Dots place_dots(const Client& client, const Techniques& techniques) {
    Dots dots = client.snapshot.dots;
    if (techniques.prediction) {
        dots.own = client.predicted_own;
    }
    if (techniques.interpolation) {
        dots.remote = interpolate_remote(client.recent_snapshots, client.shown_tick);
    }
    return dots;
}

}  // namespace dr::lab
