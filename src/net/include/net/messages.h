#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "net/game_version.h"
#include "net/link.h"
#include "sim/game_state.h"
#include "sim/input.h"
#include "sim/tick.h"

// How a client gets in and out, from the first message to the last:
//
//   client                  server
//   Join, every tick   ->
//                      <-   Snapshot, every tick (or Refusal, once for each Join)
//   Input, every tick  ->
//   Leave, a few times ->
//
// A link may lose any packet, so nothing is sent only once, and receiving something twice does no harm.

namespace dr::net {

// Client to server, every tick until the answer arrives: let me in.
struct Join {
    // Every attempt to join has another number. That is how the server tells a new client from a late copy of a Join it
    // has already dealt with.
    std::uint32_t id = 0;
    std::uint32_t version = game_version();

    bool operator==(const Join&) const = default;
};

// Server to client: you cannot play here. The client then stops asking.
struct Refusal {
    enum class Reason : std::uint8_t { ServerFull = 0, DifferentVersion = 1 };

    Reason reason = Reason::ServerFull;
    std::uint32_t server_version = game_version();

    bool operator==(const Refusal&) const = default;
};

// Client to server, a few times: the player quits. If every copy is lost, the server notices the silence.
struct Leave {
    // The one from the Join, so that a late copy cannot throw out whoever joined next.
    std::uint32_t join_id = 0;

    bool operator==(const Leave&) const = default;
};

// After this long without a packet, either side takes the other for gone. The server lets go of a silent player's keys
// long before that: see input_to_use in server.cpp.
inline constexpr int kGoneAfterTicks = 5 * sim::kTicksPerSecond;

// How the last player who flew a ship went.
enum class Departure : std::uint8_t {
    // They are still flying it, or nobody ever has.
    None = 0,
    Left = 1,
    LostConnection = 2,
};

// Client to server, once per tick: the player's Input.
//
// Only the newest one is sent, so a lost packet means the server repeats the input before it. From M2 the last few
// are sent every time, so that the client can count on each one being used.
Packet write_input(const sim::Input& input);

// Server to client, once per tick: the whole game state.
//
// Every snapshot is complete, so a lost one needs no resend: the next replaces it. The usual next step is to send only
// what changed since a snapshot the client has confirmed ("delta compression"). At eight ships it is not worth it.
struct Snapshot {
    sim::GameState state;
    // The index of the receiving player's own ship.
    int own_ship = 0;
    // For every ship, by its index. In every snapshot, and not a message of its own when somebody goes: that one could
    // be lost, but the next snapshot says it again.
    std::array<Departure, sim::kMaxShips> departures{};

    bool operator==(const Snapshot&) const = default;
};

Packet write_snapshot(const Snapshot& snapshot);

Packet write_join(const Join& join);
Packet write_refusal(const Refusal& refusal);
Packet write_leave(const Leave& leave);

// All of these return nothing for a packet that is damaged, cut short, or a different message.
std::optional<Join> read_join(const Packet& packet);
std::optional<Refusal> read_refusal(const Packet& packet);
std::optional<Leave> read_leave(const Packet& packet);
std::optional<sim::Input> read_input(const Packet& packet);
std::optional<Snapshot> read_snapshot(const Packet& packet);

}  // namespace dr::net
