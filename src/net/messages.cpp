#include "net/messages.h"

#include <algorithm>
#include <cstdint>

#include "net/byte_stream.h"

namespace dr::net {

namespace {

// The first byte of every packet.
enum class MessageType : std::uint8_t {
    Input = 1,
    Snapshot = 2,
};

void write_type(Packet& packet, MessageType type) {
    write_u8(packet, static_cast<std::uint8_t>(type));
}

void expect_type(ByteReader& reader, MessageType type) {
    if (read_u8(reader) != static_cast<std::uint8_t>(type)) {
        reader.ok = false;
    }
}

bool read_whole_packet(const ByteReader& reader) {
    return reader.ok && reader.remaining.empty();
}

}  // namespace

Packet write_input(const sim::Input& input) {
    Packet packet;
    write_type(packet, MessageType::Input);
    write_u32(packet, input.tick);
    write_vec3(packet, input.move);
    write_vec3(packet, input.turn);
    write_u8(packet, input.boost_active);
    return packet;
}

std::optional<sim::Input> read_input(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Input);
    sim::Input input;
    input.tick = read_u32(reader);
    input.move = read_vec3(reader);
    input.turn = read_vec3(reader);
    input.boost_active = read_u8(reader) != 0;
    if (!read_whole_packet(reader)) {
        return std::nullopt;
    }
    return input;
}

Packet write_snapshot(const Snapshot& snapshot) {
    Packet packet;
    write_type(packet, MessageType::Snapshot);
    write_u32(packet, snapshot.state.tick);
    write_u8(packet, static_cast<std::uint8_t>(snapshot.own_ship));

    write_u8(packet, static_cast<std::uint8_t>(std::ranges::count(snapshot.state.ships, true, &sim::Ship::active)));
    std::uint8_t index = 0;
    for (const sim::Ship& ship : snapshot.state.ships) {
        if (ship.active) {
            write_u8(packet, index);
            write_vec3(packet, ship.position);
            write_quat(packet, ship.orientation);
        }
        ++index;
    }
    return packet;
}

std::optional<Snapshot> read_snapshot(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Snapshot);
    Snapshot snapshot;
    snapshot.state.tick = read_u32(reader);
    snapshot.own_ship = read_u8(reader);

    const int ship_count = read_u8(reader);
    for (int i = 0; i < ship_count && reader.ok; ++i) {
        const std::uint8_t index = read_u8(reader);
        if (index >= sim::kMaxShips) {
            return std::nullopt;
        }
        sim::Ship& ship = snapshot.state.ships[index];
        ship.active = true;
        ship.position = read_vec3(reader);
        ship.orientation = read_quat(reader);
    }
    if (!read_whole_packet(reader) || snapshot.own_ship >= sim::kMaxShips) {
        return std::nullopt;
    }
    return snapshot;
}

}  // namespace dr::net
