#pragma once

#include <cstdint>

#include "dots.h"
#include "messages.h"
#include "net/link.h"

namespace dr::lab {

// What the client can do to hide the lag, each with its own switch.
struct Techniques {
    // "Client-side prediction": move the own dot as soon as a key is pressed, without waiting for the server.
    bool prediction = false;
};

// What the player's computer knows. It cannot look at the Server, only wait for packets.
struct Client {
    // The client_tick of the last input sent.
    std::uint32_t tick = 0;
    // The newest one received. Before the first arrives, the dots stand where every game starts.
    Snapshot snapshot;
    // Where the client expects its own dot to be, once the server has used every input sent so far.
    float predicted_own = Dots{}.own;
};

void send_input(Client& client, float direction, net::Link& link);
// Applies the input that was just sent to the own dot, by the same rule the server will use when it gets there.
void predict(Client& client, float direction, const Techniques& techniques);
void receive_snapshots(Client& client, net::Link& link);

// Where the client draws the dots. Without any technique that is wherever the newest snapshot has them: the own dot
// answers a key only after a round trip, and both move only when a packet happens to arrive.
[[nodiscard]] Dots place_dots(const Client& client, const Techniques& techniques);

}  // namespace dr::lab
