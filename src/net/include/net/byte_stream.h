#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <span>

#include "net/link.h"

namespace dr::net {

// Numbers travel in little-endian order, written byte by byte. Copying whole structs would be shorter, but would also
// send padding and tie the format to one compiler's layout.
void write_u8(Packet& packet, std::uint8_t value);
void write_u32(Packet& packet, std::uint32_t value);
void write_f32(Packet& packet, float value);
void write_vec3(Packet& packet, glm::vec3 value);
void write_quat(Packet& packet, glm::quat value);

// Reads a packet that may be cut short or hostile. Once a read fails, `ok` is false and every later read returns
// zeros, so a caller can read a whole message and check `ok` once at the end.
struct ByteReader {
    std::span<const std::byte> remaining;
    bool ok = true;
};

std::uint8_t read_u8(ByteReader& reader);
std::uint32_t read_u32(ByteReader& reader);
// Fails on infinity and NaN. One NaN in the game state would spread to everything it touches.
float read_f32(ByteReader& reader);
glm::vec3 read_vec3(ByteReader& reader);
glm::quat read_quat(ByteReader& reader);

}  // namespace dr::net
