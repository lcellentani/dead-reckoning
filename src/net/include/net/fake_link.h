#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "net/link.h"

namespace dr::net {

// All of these apply to each direction separately, so the round trip takes twice the latency.
struct FakeLinkSettings {
    double latency_seconds = 0.0;
    // Each packet takes up to this much longer, at random. That is also what puts packets out of order.
    double jitter_seconds = 0.0;
    // The chance of losing a packet, 0..1.
    double loss = 0.0;
    // Where the random numbers start. Only read when the link is made.
    std::uint32_t seed = 1;
};

// A connection inside one process that behaves like a bad network. Single-player and the tests use it.
//
// It has its own clock, which only advance() moves, so a test gives the same result every time and need not wait.
class FakeLink {
public:
    explicit FakeLink(const FakeLinkSettings& settings);

    // The two ends point into this object.
    FakeLink(const FakeLink&) = delete;
    FakeLink& operator=(const FakeLink&) = delete;

    void advance(double seconds) { now_ += seconds; }

    // For packets sent from now on. Those already on their way keep the delay they were given.
    void change_settings(const FakeLinkSettings& settings) { settings_ = settings; }

    Link& client_end() { return client_end_; }

    Link& server_end() { return server_end_; }

private:
    struct InFlight {
        double arrives_at;
        Packet packet;
    };

    using Queue = std::vector<InFlight>;

    class End : public Link {
    public:
        End(FakeLink& link, Queue& outgoing, Queue& incoming) : link_(link), outgoing_(outgoing), incoming_(incoming) {}

        void send(Packet packet) override;
        std::optional<Packet> receive() override;

    private:
        FakeLink& link_;
        Queue& outgoing_;
        Queue& incoming_;
    };

    // 0..1, the same on every platform. std::uniform_real_distribution is not.
    double random_fraction();

    FakeLinkSettings settings_;
    std::mt19937 random_;
    double now_ = 0.0;
    Queue to_server_;
    Queue to_client_;
    End client_end_{*this, to_server_, to_client_};
    End server_end_{*this, to_client_, to_server_};
};

}  // namespace dr::net
