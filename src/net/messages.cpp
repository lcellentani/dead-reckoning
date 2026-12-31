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
    // These two must keep their numbers, and what is in them must keep its place, or versions that do not match cannot
    // even tell each other so.
    Join = 3,
    Refusal = 4,
    Leave = 5,
};

void write_type(Packet& packet, MessageType type) {
    write_u8(packet, static_cast<std::uint8_t>(type));
}

void expect_type(ByteReader& reader, MessageType type) {
    if (read_u8(reader) != static_cast<std::uint8_t>(type)) {
        reader.ok = false;
    }
}

// The functions below unpack each struct by naming all its fields. If a field is added, they stop compiling until it is
// named here. Then write it and read it, or leave it out and say why. messages_test.cpp catches one that is named but
// forgotten.

bool read_whole_packet(const ByteReader& reader) {
    return reader.ok && reader.remaining.empty();
}

void write_flight(Packet& packet, const sim::Flight& flight) {
    const auto& [top_speed, drag] = flight;
    write_f32(packet, top_speed);
    write_f32(packet, drag);
}

sim::Flight read_flight(ByteReader& reader) {
    sim::Flight flight;
    auto& [top_speed, drag] = flight;
    top_speed = read_f32(reader);
    drag = read_f32(reader);
    return flight;
}

}  // namespace

Packet write_input(const sim::Input& input) {
    Packet packet;
    write_type(packet, MessageType::Input);
    const auto& [tick, move, turn, auto_level] = input;
    write_u32(packet, tick);
    write_vec3(packet, move);
    write_vec3(packet, turn);
    write_u8(packet, auto_level ? 1 : 0);
    return packet;
}

std::optional<sim::Input> read_input(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Input);
    sim::Input input;
    auto& [tick, move, turn, auto_level] = input;
    tick = read_u32(reader);
    move = read_vec3(reader);
    turn = read_vec3(reader);
    auto_level = read_u8(reader) != 0;
    if (!read_whole_packet(reader)) {
        return std::nullopt;
    }
    return input;
}

Packet write_snapshot(const Snapshot& snapshot) {
    Packet packet;
    write_type(packet, MessageType::Snapshot);
    const auto& [state, own_ship, departures] = snapshot;
    const auto& [tick, flight, ships] = state;
    write_u32(packet, tick);
    write_flight(packet, flight);
    write_u8(packet, static_cast<std::uint8_t>(own_ship));

    write_u8(packet, static_cast<std::uint8_t>(std::ranges::count(ships, true, &sim::Ship::active)));
    std::uint8_t index = 0;
    for (const sim::Ship& ship : ships) {
        // `active` is not written: only active ships are sent.
        const auto& [active, position, velocity, orientation] = ship;
        if (active) {
            write_u8(packet, index);
            write_vec3(packet, position);
            write_vec3(packet, velocity);
            write_quat(packet, orientation);
        }
        ++index;
    }
    for (const Departure departure : departures) {
        write_u8(packet, static_cast<std::uint8_t>(departure));
    }
    return packet;
}

std::optional<Snapshot> read_snapshot(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Snapshot);
    Snapshot snapshot;
    auto& [state, own_ship, departures] = snapshot;
    auto& [tick, flight, ships] = state;
    tick = read_u32(reader);
    flight = read_flight(reader);
    own_ship = read_u8(reader);

    const int ship_count = read_u8(reader);
    for (int i = 0; i < ship_count && reader.ok; ++i) {
        const std::uint8_t index = read_u8(reader);
        if (index >= sim::kMaxShips) {
            return std::nullopt;
        }
        auto& [active, position, velocity, orientation] = ships[index];
        active = true;
        position = read_vec3(reader);
        velocity = read_vec3(reader);
        orientation = read_quat(reader);
    }
    for (Departure& departure : departures) {
        const std::uint8_t value = read_u8(reader);
        if (value > static_cast<std::uint8_t>(Departure::LostConnection)) {
            return std::nullopt;
        }
        departure = static_cast<Departure>(value);
    }
    if (!read_whole_packet(reader) || own_ship >= sim::kMaxShips) {
        return std::nullopt;
    }
    return snapshot;
}

Packet write_join(const Join& join) {
    Packet packet;
    write_type(packet, MessageType::Join);
    const auto& [id, version] = join;
    write_u32(packet, version);
    write_u32(packet, id);
    return packet;
}

std::optional<Join> read_join(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Join);
    Join join;
    auto& [id, version] = join;
    version = read_u32(reader);
    id = read_u32(reader);
    // Another version may send more than we know of. It must still get its answer.
    if (!reader.ok || (version == game_version() && !reader.remaining.empty())) {
        return std::nullopt;
    }
    return join;
}

Packet write_refusal(const Refusal& refusal) {
    Packet packet;
    write_type(packet, MessageType::Refusal);
    const auto& [reason, server_version] = refusal;
    write_u8(packet, static_cast<std::uint8_t>(reason));
    write_u32(packet, server_version);
    return packet;
}

std::optional<Refusal> read_refusal(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Refusal);
    Refusal refusal;
    auto& [reason, server_version] = refusal;
    const std::uint8_t reason_value = read_u8(reader);
    server_version = read_u32(reader);
    if (!read_whole_packet(reader) || reason_value > static_cast<std::uint8_t>(Refusal::Reason::DifferentVersion)) {
        return std::nullopt;
    }
    reason = static_cast<Refusal::Reason>(reason_value);
    return refusal;
}

Packet write_leave(const Leave& leave) {
    Packet packet;
    write_type(packet, MessageType::Leave);
    const auto& [join_id] = leave;
    write_u32(packet, join_id);
    return packet;
}

std::optional<Leave> read_leave(const Packet& packet) {
    ByteReader reader{.remaining = packet};
    expect_type(reader, MessageType::Leave);
    Leave leave;
    auto& [join_id] = leave;
    join_id = read_u32(reader);
    if (!read_whole_packet(reader)) {
        return std::nullopt;
    }
    return leave;
}

}  // namespace dr::net
