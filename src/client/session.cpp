#include "client/session.h"

namespace dr::client {

void send_input(Session& session, sim::Input input, net::Link& link) {
    input.tick = ++session.input_tick;
    link.send(net::write_input(input));
}

void receive_snapshots(Session& session, net::Link& link) {
    while (const auto packet = link.receive()) {
        const std::optional<net::Snapshot> snapshot = net::read_snapshot(*packet);
        // Packets can overtake each other. Showing an older snapshot would make everything jump back.
        if (snapshot && (!session.snapshot || snapshot->state.tick > session.snapshot->state.tick)) {
            session.snapshot = snapshot;
        }
    }
}

}  // namespace dr::client
