#pragma once

// The netcode lab: a game so small that the netcode is all there is to see. Two dots move on a line. One is the
// player's, one belongs to somebody else.
//
// Owns: a server and a client in one process, joined by the game's own fake link.
// Does not own: anything the game uses. No game code depends on the lab.
//
// Start reading at Lab::tick in lab.cpp, then server.cpp and client.cpp.

#include "client.h"
#include "dots.h"
#include "net/fake_link.h"
#include "server.h"

namespace dr::lab {

// Both sides at the same moment. A real client could never draw this, because it cannot see the server.
struct Picture {
    // Where the server has the dots right now.
    Dots server;
    // Where the client draws them.
    Dots client;
};

[[nodiscard]] Picture blend(const Picture& previous, const Picture& latest, float fraction);

class Lab {
public:
    explicit Lab(const net::FakeLinkSettings& link_settings);

    // One tick for both sides. Direction is the player's key, as in move_dot().
    void tick(float direction, const Techniques& techniques = {});

    void change_link(const net::FakeLinkSettings& settings) { link_.change_settings(settings); }

    // After the last tick, and after the one before it.
    [[nodiscard]] const Picture& latest() const { return latest_; }

    [[nodiscard]] const Picture& previous() const { return previous_; }

private:
    net::FakeLink link_;
    Server server_;
    Client client_;
    Picture previous_;
    Picture latest_;
};

}  // namespace dr::lab
