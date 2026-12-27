#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace dr::net {

using Packet = std::vector<std::byte>;

// One end of a connection between a client and the server. The only way to send bytes.
//
// It promises as little as UDP does: a packet arrives whole or not at all, and packets can arrive late or out of
// order. We never wait for a lost one to be resent, as TCP would, because by then a newer one has replaced it.
//
// FakeLink is the only version so far. Real play over UDP comes in M2.
class Link {
public:
    virtual ~Link() = default;

    virtual void send(Packet packet) = 0;
    // The next packet that has arrived, or nothing.
    virtual std::optional<Packet> receive() = 0;
};

}  // namespace dr::net
