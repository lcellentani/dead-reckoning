#include "net/byte_stream.h"

#include <bit>
#include <cmath>

namespace dr::net {

void write_u8(Packet& packet, std::uint8_t value) {
    packet.push_back(static_cast<std::byte>(value));
}

void write_u32(Packet& packet, std::uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) {
        packet.push_back(static_cast<std::byte>((value >> shift) & 0xFFu));
    }
}

void write_f32(Packet& packet, float value) {
    write_u32(packet, std::bit_cast<std::uint32_t>(value));
}

void write_vec3(Packet& packet, glm::vec3 value) {
    write_f32(packet, value.x);
    write_f32(packet, value.y);
    write_f32(packet, value.z);
}

void write_quat(Packet& packet, glm::quat value) {
    write_f32(packet, value.w);
    write_f32(packet, value.x);
    write_f32(packet, value.y);
    write_f32(packet, value.z);
}

std::uint8_t read_u8(ByteReader& reader) {
    if (reader.remaining.empty()) {
        reader.ok = false;
        return 0;
    }
    const auto value = std::to_integer<std::uint8_t>(reader.remaining.front());
    reader.remaining = reader.remaining.subspan(1);
    return value;
}

std::uint32_t read_u32(ByteReader& reader) {
    std::uint32_t value = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        value |= static_cast<std::uint32_t>(read_u8(reader)) << shift;
    }
    return reader.ok ? value : 0;
}

float read_f32(ByteReader& reader) {
    const float value = std::bit_cast<float>(read_u32(reader));
    if (!std::isfinite(value)) {
        reader.ok = false;
        return 0.0f;
    }
    return value;
}

// Separate statements, because the order in which function arguments are evaluated is unspecified.
glm::vec3 read_vec3(ByteReader& reader) {
    glm::vec3 value;
    value.x = read_f32(reader);
    value.y = read_f32(reader);
    value.z = read_f32(reader);
    return value;
}

glm::quat read_quat(ByteReader& reader) {
    glm::quat value;
    value.w = read_f32(reader);
    value.x = read_f32(reader);
    value.y = read_f32(reader);
    value.z = read_f32(reader);
    return value;
}

}  // namespace dr::net
