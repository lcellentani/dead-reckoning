#include "messages.h"

#include "net/byte_stream.h"

namespace dr::lab {

net::Packet write_input(const Input& input) {
    net::Packet packet;
    net::write_u32(packet, input.client_tick);
    net::write_f32(packet, input.direction);
    return packet;
}

net::Packet write_snapshot(const Snapshot& snapshot) {
    net::Packet packet;
    net::write_u32(packet, snapshot.server_tick);
    net::write_u32(packet, snapshot.last_used_input);
    net::write_f32(packet, snapshot.dots.own);
    net::write_f32(packet, snapshot.dots.remote);
    return packet;
}

std::optional<Input> read_input(const net::Packet& packet) {
    net::ByteReader reader{.remaining = packet};
    Input input;
    input.client_tick = net::read_u32(reader);
    input.direction = net::read_f32(reader);
    return reader.ok ? std::optional(input) : std::nullopt;
}

std::optional<Snapshot> read_snapshot(const net::Packet& packet) {
    net::ByteReader reader{.remaining = packet};
    Snapshot snapshot;
    snapshot.server_tick = net::read_u32(reader);
    snapshot.last_used_input = net::read_u32(reader);
    snapshot.dots.own = net::read_f32(reader);
    snapshot.dots.remote = net::read_f32(reader);
    return reader.ok ? std::optional(snapshot) : std::nullopt;
}

}  // namespace dr::lab
