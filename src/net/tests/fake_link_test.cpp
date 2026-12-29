#include "net/fake_link.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

#include "sim/tick.h"

using namespace dr;

namespace {

net::Packet numbered(int number) {
    return {static_cast<std::byte>(number)};
}

std::vector<int> receive_all(net::Link& link) {
    std::vector<int> numbers;
    while (const auto packet = link.receive()) {
        numbers.push_back(std::to_integer<int>(packet->at(0)));
    }
    return numbers;
}

}  // namespace

TEST_CASE("a packet arrives after the latency, at the other end only") {
    net::FakeLink link({.latency_seconds = 0.05});
    link.client_end().send(numbered(7));

    link.advance(0.04);
    CHECK(receive_all(link.server_end()).empty());
    link.advance(0.02);
    CHECK(receive_all(link.client_end()).empty());
    CHECK(receive_all(link.server_end()) == std::vector{7});
}

TEST_CASE("without jitter, packets keep their order") {
    net::FakeLink link({});
    for (int i = 0; i < 5; ++i) {
        link.server_end().send(numbered(i));
    }
    CHECK(receive_all(link.client_end()) == std::vector{0, 1, 2, 3, 4});
}

TEST_CASE("without jitter, a packet sent every tick arrives every tick") {
    // 1, 3 and 6 ticks. Exact multiples are where rounding could make a packet a tick early or late.
    for (const int latency_ticks : {1, 3, 6}) {
        net::FakeLink link({.latency_seconds = latency_ticks / 60.0});
        for (int tick = 0; tick < 100'000; ++tick) {
            link.advance(sim::kTickSeconds);
            link.client_end().send(numbered(tick % 256));
            const std::vector<int> arrived = receive_all(link.server_end());
            if (tick >= latency_ticks) {
                REQUIRE(arrived == std::vector{(tick - latency_ticks) % 256});
            }
        }
    }
}

TEST_CASE("changed settings apply to packets sent from then on, not to those on their way") {
    net::FakeLink link({.latency_seconds = 0.05});
    link.client_end().send(numbered(1));
    link.change_settings({.latency_seconds = 0.2});
    link.client_end().send(numbered(2));

    link.advance(0.06);
    CHECK(receive_all(link.server_end()) == std::vector{1});
    link.advance(0.13);
    CHECK(receive_all(link.server_end()).empty());
    link.advance(0.02);
    CHECK(receive_all(link.server_end()) == std::vector{2});
}

TEST_CASE("jitter delays packets by different amounts, so some arrive out of order") {
    net::FakeLink link({.latency_seconds = 0.05, .jitter_seconds = 0.02});
    for (int i = 0; i < 50; ++i) {
        link.client_end().send(numbered(i));
    }
    link.advance(0.0499);
    CHECK(receive_all(link.server_end()).empty());
    link.advance(0.0202);
    std::vector<int> arrived = receive_all(link.server_end());
    CHECK(arrived.size() == 50);
    CHECK_FALSE(std::ranges::is_sorted(arrived));
}

TEST_CASE("the share of lost packets matches the setting, and the same seed loses the same ones") {
    const auto run = [] {
        net::FakeLink link({.loss = 0.05, .seed = 3});
        std::vector<int> arrived;
        for (int i = 0; i < 10'000; ++i) {
            link.client_end().send(numbered(i % 256));
            std::ranges::copy(receive_all(link.server_end()), std::back_inserter(arrived));
        }
        return arrived;
    };
    const std::vector<int> arrived = run();
    CHECK(arrived.size() > 9'400);
    CHECK(arrived.size() < 9'600);
    CHECK(arrived == run());
}
