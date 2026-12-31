#include "net/messages.h"

#include <doctest/doctest.h>

#include <array>
#include <bit>
#include <cstddef>
#include <limits>

using namespace dr;

namespace {

net::Snapshot two_ship_snapshot() {
    net::Snapshot snapshot;
    snapshot.state.tick = 123'456;
    snapshot.state.ships[1] = {.active = true, .position = {1.0f, -2.0f, 3.5f}};
    snapshot.state.ships[6] = {.active = true, .orientation = {0.5f, 0.5f, -0.5f, 0.5f}};
    snapshot.own_ship = 6;
    return snapshot;
}

// A value with every byte set, so that no field has its default. It names no field, so it covers ones added later.
// The byte is 1 because most others are not a valid bool.
template <typename T>
T poisoned() {
    std::array<std::byte, sizeof(T)> bytes;
    bytes.fill(std::byte{1});
    return std::bit_cast<T>(bytes);
}

}  // namespace

// If one of these fails, a field was added but is not written or not read in messages.cpp. If it is left out on
// purpose, set it to its default in `sent` here, and say why.
TEST_CASE("every field of an input is sent") {
    const auto sent = poisoned<sim::Input>();
    const auto received = net::read_input(net::write_input(sent));
    REQUIRE(received.has_value());
    CHECK((*received == sent));
}

TEST_CASE("every field of a snapshot is sent") {
    auto sent = poisoned<net::Snapshot>();
    // The poison is not a valid index.
    sent.own_ship = 3;
    const auto received = net::read_snapshot(net::write_snapshot(sent));
    REQUIRE(received.has_value());
    CHECK((*received == sent));
}

TEST_CASE("every field of the messages for joining and leaving is sent") {
    const auto join = poisoned<net::Join>();
    CHECK((net::read_join(net::write_join(join)) == join));
    const auto refusal = poisoned<net::Refusal>();
    CHECK((net::read_refusal(net::write_refusal(refusal)) == refusal));
    const auto leave = poisoned<net::Leave>();
    CHECK((net::read_leave(net::write_leave(leave)) == leave));
}

// Written out byte by byte, because this must stay the same in every version there will ever be. If it fails, change
// messages.cpp back and not the test.
TEST_CASE("versions that do not match can still tell each other so") {
    const net::Packet join = net::write_join({.id = 0x05060708, .version = 0x01020304});
    const net::Packet join_expected{std::byte{3}, std::byte{4}, std::byte{3}, std::byte{2}, std::byte{1},
                                    std::byte{8}, std::byte{7}, std::byte{6}, std::byte{5}};
    CHECK(join == join_expected);
    const net::Packet refusal =
        net::write_refusal({.reason = net::Refusal::Reason::DifferentVersion, .server_version = 0x01020304});
    const net::Packet refusal_expected{std::byte{4}, std::byte{1}, std::byte{4},
                                       std::byte{3}, std::byte{2}, std::byte{1}};
    CHECK(refusal == refusal_expected);

    net::Packet longer = join;
    longer.push_back(std::byte{0});
    REQUIRE(net::read_join(longer).has_value());
    CHECK(net::read_join(longer)->version == 0x01020304);

    net::Packet damaged = net::write_join({.id = 1});
    damaged.push_back(std::byte{0});
    CHECK_FALSE(net::read_join(damaged).has_value());
}

TEST_CASE("an input survives the trip") {
    const sim::Input sent{.tick = 0x01020304, .move = {0.25f, -1.0f, 0.0f}, .turn = {1.0f, 0.5f, -0.5f}};
    const auto received = net::read_input(net::write_input(sent));
    REQUIRE(received.has_value());
    CHECK(received->tick == sent.tick);
    CHECK(received->move == sent.move);
    CHECK(received->turn == sent.turn);
}

TEST_CASE("a snapshot survives the trip, with free slots still free") {
    const net::Snapshot sent = two_ship_snapshot();
    const auto received = net::read_snapshot(net::write_snapshot(sent));
    REQUIRE(received.has_value());
    CHECK(received->state.tick == sent.state.tick);
    CHECK(received->own_ship == 6);
    CHECK(received->state.ships[1].position == sent.state.ships[1].position);
    CHECK(received->state.ships[6].orientation == sent.state.ships[6].orientation);
    CHECK_FALSE(received->state.ships[0].active);
}

TEST_CASE("a packet cut short at any point, or with extra bytes, is refused") {
    const net::Packet whole = net::write_snapshot(two_ship_snapshot());
    for (std::size_t size = 0; size < whole.size(); ++size) {
        net::Packet cut = whole;
        cut.resize(size);
        CHECK_FALSE(net::read_snapshot(cut).has_value());
    }
    net::Packet longer = whole;
    longer.push_back(std::byte{0});
    CHECK_FALSE(net::read_snapshot(longer).has_value());
}

TEST_CASE("a packet of the wrong type is refused") {
    CHECK_FALSE(net::read_input(net::write_snapshot(two_ship_snapshot())).has_value());
    CHECK_FALSE(net::read_snapshot(net::write_input({})).has_value());
}

TEST_CASE("an input with NaN or infinity is refused") {
    CHECK_FALSE(net::read_input(net::write_input({.move = {std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f}})));
    CHECK_FALSE(net::read_input(net::write_input({.turn = {0.0f, std::numeric_limits<float>::infinity(), 0.0f}})));
}

TEST_CASE("a ship index outside the state is refused") {
    net::Snapshot snapshot = two_ship_snapshot();
    snapshot.own_ship = sim::kMaxShips;
    CHECK_FALSE(net::read_snapshot(net::write_snapshot(snapshot)).has_value());

    net::Packet packet = net::write_snapshot(two_ship_snapshot());
    // The first ship's index comes after the type, the tick, the flight values, own_ship and the ship count.
    packet.at(15) = std::byte{200};
    CHECK_FALSE(net::read_snapshot(packet).has_value());
}
