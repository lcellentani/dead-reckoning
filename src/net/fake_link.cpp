#include "net/fake_link.h"

#include <algorithm>
#include <utility>

namespace dr::net {

namespace {

// The clock adds up many ticks, so it is off by a tiny rounding error. Without this margin, a packet with a latency of
// exactly three ticks would now and then need a fourth, and motion would stutter on a link without jitter.
constexpr double kRoundingSeconds = 1e-6;

}  // namespace

FakeLink::FakeLink(const FakeLinkSettings& settings) : settings_(settings), random_(settings.seed) {}

double FakeLink::random_fraction() {
    return static_cast<double>(random_()) / (static_cast<double>(std::mt19937::max()) + 1.0);
}

void FakeLink::End::send(Packet packet) {
    if (link_.random_fraction() < link_.settings_.loss) {
        return;
    }
    const double delay = link_.settings_.latency_seconds + link_.settings_.jitter_seconds * link_.random_fraction();
    outgoing_.push_back({.arrives_at = link_.now_ + delay, .packet = std::move(packet)});
}

std::optional<Packet> FakeLink::End::receive() {
    // min_element returns the first of equals, so without jitter packets stay in the order they were sent.
    const auto next = std::ranges::min_element(incoming_, {}, &InFlight::arrives_at);
    if (next == incoming_.end() || next->arrives_at > link_.now_ + kRoundingSeconds) {
        return std::nullopt;
    }
    Packet packet = std::move(next->packet);
    incoming_.erase(next);
    return packet;
}

}  // namespace dr::net
