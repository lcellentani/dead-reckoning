#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "net/link.h"

namespace dr::net {

// The port a server listens on unless told otherwise. No meaning, and not used by anything well known.
inline constexpr std::uint16_t kDefaultPort = 47300;

// Links over a real network, by UDP. The work is done by ENet, which finds out who is at the other end and notices when
// they are gone.
//
// We use nothing else of it. ENet can also resend lost packets and put them in order, but a Link promises neither:
// waiting for a lost packet would hold up the newer ones behind it.
class UdpHost;

// The server's side: one port, and a link for each client that can reach it at the same time.
class UdpServer {
public:
    enum class Reach {
        // Only programs on this computer. Windows then does not ask to open its firewall.
        ThisComputer,
        Network,
    };

    // More than there are ships, so that a full server can still tell a client that it is full.
    static constexpr int kMaxClients = 16;

    // Port 0 lets the system pick a free one. Throws std::runtime_error if the port is taken.
    UdpServer(std::uint16_t port, Reach reach);
    ~UdpServer();

    UdpServer(const UdpServer&) = delete;
    UdpServer& operator=(const UdpServer&) = delete;

    [[nodiscard]] std::uint16_t port() const;

    // They all exist from the start. A link without a client at the other end receives nothing, and what is sent on it
    // is dropped. Once a client is gone, the next one may get the same link.
    [[nodiscard]] std::vector<Link*> links();

private:
    std::unique_ptr<UdpHost> host_;
};

// The client's side: one link to a server.
//
// It connects by itself, and does so again whenever the connection breaks. Until then the link behaves like one that
// loses every packet, so whoever uses it has nothing more to handle.
class UdpClient {
public:
    // The address is a name or numbers, such as "localhost" or "192.168.1.20". IPv4 only, because of ENet. Throws
    // std::runtime_error if there is no such name.
    UdpClient(const std::string& address, std::uint16_t port);
    ~UdpClient();

    UdpClient(const UdpClient&) = delete;
    UdpClient& operator=(const UdpClient&) = delete;

    [[nodiscard]] Link& link();

private:
    std::unique_ptr<UdpHost> host_;
};

}  // namespace dr::net
