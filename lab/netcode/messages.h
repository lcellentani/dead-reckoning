#pragma once

#include <cstdint>
#include <optional>

#include "dots.h"
#include "net/link.h"

namespace dr::lab {

// Client to server, once per tick.
struct Input {
    // The client's own count, from 1, so the server can tell which of two inputs is newer. 0 means "none yet".
    std::uint32_t client_tick = 0;
    // As in move_dot().
    float direction = 0.0f;

    bool operator==(const Input&) const = default;
};

// Server to client, once per tick: the whole state, so a lost one is simply replaced by the next.
struct Snapshot {
    // The server's own count. It does not say which Input the server had got to: that depends on what got through.
    std::uint32_t server_tick = 0;
    // That is what this says: the client_tick of the newest input that has moved the own dot. 0 means "none yet".
    std::uint32_t last_used_input = 0;
    Dots dots;

    bool operator==(const Snapshot&) const = default;
};

[[nodiscard]] net::Packet write_input(const Input& input);
[[nodiscard]] net::Packet write_snapshot(const Snapshot& snapshot);

// Inputs are only read by the server, and snapshots only by the client.
//
// Both return nothing for a packet that is damaged or cut short. The reader then goes on as if it had never arrived.
[[nodiscard]] std::optional<Input> read_input(const net::Packet& packet);
[[nodiscard]] std::optional<Snapshot> read_snapshot(const net::Packet& packet);

}  // namespace dr::lab
