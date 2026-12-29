#pragma once

#include <cstdint>
#include <optional>

#include "dots.h"
#include "net/link.h"

namespace dr::lab {

// Client to server, once per tick.
struct Input {
    // Counts up from 1, so the server can tell which of two inputs is newer. 0 means "none yet".
    std::uint32_t tick = 0;
    // As in move_dot().
    float direction = 0.0f;

    bool operator==(const Input&) const = default;
};

// Server to client, once per tick: the whole state, so a lost one is simply replaced by the next.
struct Snapshot {
    // The server's own tick, which has nothing to do with the tick of an Input.
    std::uint32_t tick = 0;
    Dots dots;

    bool operator==(const Snapshot&) const = default;
};

[[nodiscard]] net::Packet write_input(const Input& input);
[[nodiscard]] net::Packet write_snapshot(const Snapshot& snapshot);

// Both return nothing for a packet that is damaged or cut short.
[[nodiscard]] std::optional<Input> read_input(const net::Packet& packet);
[[nodiscard]] std::optional<Snapshot> read_snapshot(const net::Packet& packet);

}  // namespace dr::lab
