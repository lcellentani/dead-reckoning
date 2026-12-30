#pragma once

#include <cstdint>
#include <vector>

#include "dots.h"
#include "messages.h"
#include "net/link.h"

namespace dr::lab {

// What the client can do to hide the lag, each with its own switch.
struct Techniques {
    // "Client-side prediction": move the own dot as soon as a key is pressed, without waiting for the server.
    bool prediction = false;
    // Correct the predicted dot whenever a snapshot arrives. Does nothing without prediction. See reconcile.h.
    bool reconciliation = false;
    // Move the remote dot evenly from snapshot to snapshot, however unevenly they arrive. See interpolate.h.
    bool interpolation = false;
};

// What the player's computer knows. It cannot look at the Server, only wait for packets.
struct Client {
    // The client_tick of the last input sent.
    std::uint32_t tick = 0;
    // The newest one received. Before the first arrives, the dots stand where every game starts.
    Snapshot snapshot;
    // Where the client expects its own dot to be, once the server has used every input sent so far.
    float predicted_own = Dots{}.own;
    // The inputs sent over the last few seconds, oldest first. The server may not have used the newest ones yet.
    std::vector<Input> sent_inputs;
    // Those received over the last second, sorted by server_tick, oldest first. Lost ones leave gaps. Starts with where
    // every game starts, so it is never empty.
    std::vector<Snapshot> recent_snapshots{Snapshot{}};
    // The moment at which the remote dot is shown, as a server_tick with a fraction. It lies this far in the past, so
    // that the snapshots on both sides of it have usually arrived: the "interpolation delay".
    static constexpr double kInterpolationDelay = 6.0;  // ticks, so 100 ms
    double shown_tick = -kInterpolationDelay;
};

void send_input(Client& client, float direction, net::Link& link);
// Applies the input that was just sent to the own dot, by the same rule the server will use when it gets there.
void predict(Client& client, float direction, const Techniques& techniques);
void receive_snapshots(Client& client, net::Link& link, const Techniques& techniques);
// Moves the remote dot's clock on by one tick, a little more or less if it has drifted from where it should be.
void advance_shown_tick(Client& client);

// Where the client draws the dots. Without any technique that is wherever the newest snapshot has them: the own dot
// answers a key only after a round trip, and both move only when a packet happens to arrive.
[[nodiscard]] Dots place_dots(const Client& client, const Techniques& techniques);

}  // namespace dr::lab
