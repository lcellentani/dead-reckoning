#pragma once

#include <cstdint>

#include "dots.h"
#include "messages.h"
#include "net/link.h"

namespace dr::lab {

// The server decides where both dots are. The client only ever hears about it, later ("server authority").
struct Server {
    std::uint32_t tick = 0;
    Dots dots;
    // The newest one received.
    Input input;
};

// Receives inputs, moves both dots once, and sends a snapshot.
void tick(Server& server, net::Link& link);

}  // namespace dr::lab
