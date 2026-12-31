#include "client/session.h"

namespace dr::client {

void send_input(Session& session, sim::Input input, net::Link& link) {
    if (session.refusal) {
        return;
    }
    if (!session.snapshot) {
        link.send(net::write_join({.id = session.join_id}));
    }
    // Together with the Join and not after its answer, so that the ship moves in the tick in which it appears.
    input.tick = ++session.input_tick;
    link.send(net::write_input(input));
}

void receive_snapshots(Session& session, net::Link& link) {
    ++session.silent_ticks;
    while (const auto packet = link.receive()) {
        if (const auto refusal = net::read_refusal(*packet)) {
            session.refusal = refusal;
        }
        const std::optional<net::Snapshot> snapshot = net::read_snapshot(*packet);
        if (!snapshot) {
            continue;
        }
        session.silent_ticks = 0;
        // Packets can overtake each other. Showing an older snapshot would make everything jump back.
        if (!session.snapshot || snapshot->state.tick > session.snapshot->state.tick) {
            session.snapshot = snapshot;
        }
    }
    if (session.snapshot && session.silent_ticks >= net::kGoneAfterTicks) {
        // The input ticks go on, and do not start again at 1: an input sent before this could still arrive after the
        // new Join, and with a higher tick it would make the server ignore all that follow.
        session = {.join_id = session.join_id + 1, .input_tick = session.input_tick};
    }
}

void leave(const Session& session, net::Link& link) {
    // Each copy may be lost. With 5% loss, all ten are lost once in 10^13 times.
    constexpr int kCopies = 10;
    for (int i = 0; i < kCopies; ++i) {
        link.send(net::write_leave({.join_id = session.join_id}));
    }
}

}  // namespace dr::client
