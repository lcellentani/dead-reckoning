#include "net/udp_link.h"

#include <enet/enet.h>

#include <cstddef>
#include <deque>
#include <optional>
#include <stdexcept>
#include <utility>

#include "net/messages.h"
#include "sim/tick.h"

namespace dr::net {

namespace {

// How long ENet keeps an end that does not answer. Longer than `server` waits for a silent player, so that `server`
// decides who is still in the game, and the connection is still there for a player who comes back.
constexpr enet_uint32 kPeerTimeoutMs = 6000;
static_assert(kPeerTimeoutMs > 1000 * kGoneAfterTicks / sim::kTicksPerSecond);
// How long one attempt to connect may take before the next.
constexpr enet_uint32 kConnectTimeoutMs = 2000;

void set_timeout(ENetPeer& peer, enet_uint32 milliseconds) {
    // The first number only matters when the other two differ.
    enet_peer_timeout(&peer, ENET_PEER_TIMEOUT_LIMIT, milliseconds, milliseconds);
}

ENetAddress resolve(const std::string& address, std::uint16_t port) {
    ENetAddress result{};
    result.port = port;
    if (enet_address_set_host(&result, address.c_str()) != 0) {
        throw std::runtime_error("there is no computer called \"" + address + "\"");
    }
    return result;
}

}  // namespace

// One ENet host is one UDP socket and the peers it talks to. A server has many peers, a client one.
class UdpHost {
public:
    UdpHost(const ENetAddress* listen_on, std::size_t peer_count) {
        // Counted by ENet, so each host can do it. On Windows this also makes short sleeps accurate to about 1 ms.
        if (enet_initialize() != 0) {
            throw std::runtime_error("the network could not be started");
        }
        constexpr std::size_t kChannels = 1;
        constexpr enet_uint32 kNoBandwidthLimit = 0;
        host_ = enet_host_create(listen_on, peer_count, kChannels, kNoBandwidthLimit, kNoBandwidthLimit);
        if (host_ == nullptr) {
            enet_deinitialize();
            throw std::runtime_error(listen_on != nullptr
                                         ? "port " + std::to_string(listen_on->port) + " cannot be used, or is taken"
                                         : "no UDP socket could be opened");
        }
        for (std::size_t i = 0; i < peer_count; ++i) {
            ends_.emplace_back(*this, host_->peers[i]);
            host_->peers[i].data = &ends_.back();
        }
    }

    ~UdpHost() {
        // A server tells its clients, so that they look for the next one at once. A client just goes: ENet would throw
        // away whatever arrives together with its goodbye, and that is the Leave. The server's ENet then keeps the
        // connection until its timeout, which costs nothing.
        if (!server_) {
            for (End& end : ends_) {
                enet_peer_disconnect_now(&end.peer, 0);
            }
        }
        enet_host_destroy(host_);
        enet_deinitialize();
    }

    UdpHost(const UdpHost&) = delete;
    UdpHost& operator=(const UdpHost&) = delete;

    // From now on, connects to this address whenever there is no connection.
    void keep_connected_to(const ENetAddress& address) {
        server_ = address;
        connect();
    }

    [[nodiscard]] std::uint16_t port() const {
        ENetAddress address{};
        enet_socket_get_address(host_->socket, &address);
        return address.port;
    }

    [[nodiscard]] std::vector<Link*> links() {
        std::vector<Link*> links;
        for (End& end : ends_) {
            links.push_back(&end);
        }
        return links;
    }

private:
    class End : public Link {
    public:
        End(UdpHost& host, ENetPeer& enet_peer) : peer(enet_peer), host_(host) {}

        void send(Packet packet) override {
            if (peer.state != ENET_PEER_STATE_CONNECTED) {
                return;
            }
            // "Unsequenced" is ENet's word for plain UDP: neither resent nor put in order. By default it would throw
            // away a packet that was overtaken by a newer one, but interpolation still has a use for it.
            ENetPacket* enet_packet = enet_packet_create(packet.data(), packet.size(), ENET_PACKET_FLAG_UNSEQUENCED);
            if (enet_peer_send(&peer, 0, enet_packet) != 0) {
                enet_packet_destroy(enet_packet);
            }
            // Now, and not with the next packet that happens to be received.
            enet_host_flush(host_.host_);
        }

        std::optional<Packet> receive() override {
            if (arrived.empty()) {
                host_.receive_all();
            }
            if (arrived.empty()) {
                return std::nullopt;
            }
            Packet packet = std::move(arrived.front());
            arrived.pop_front();
            return packet;
        }

        ENetPeer& peer;
        std::deque<Packet> arrived;

    private:
        UdpHost& host_;
    };

    void connect() {
        ENetPeer* peer = enet_host_connect(host_, &*server_, 1, 0);
        // There is one peer, and it is free: this is only called at the start and when it has disconnected.
        set_timeout(*peer, kConnectTimeoutMs);
    }

    // Hands every packet that has arrived to the end it is for. One socket serves them all.
    void receive_all() {
        ENetEvent event{};
        while (enet_host_service(host_, &event, 0) > 0) {
            End& end = *static_cast<End*>(event.peer->data);
            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT:
                    end.arrived.clear();
                    set_timeout(end.peer, kPeerTimeoutMs);
                    // ENet drops packets by itself when the round trip gets longer, to spare a crowded connection. Its
                    // measure for that is jitter, and we send little, so it would only add loss. 0 turns it off.
                    enet_peer_throttle_configure(&end.peer, ENET_PEER_PACKET_THROTTLE_INTERVAL,
                                                 ENET_PEER_PACKET_THROTTLE_SCALE, 0);
                    break;
                case ENET_EVENT_TYPE_RECEIVE: {
                    const auto* bytes = reinterpret_cast<const std::byte*>(event.packet->data);
                    end.arrived.emplace_back(bytes, bytes + event.packet->dataLength);
                    enet_packet_destroy(event.packet);
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT:
                    if (server_) {
                        connect();
                    }
                    break;
                case ENET_EVENT_TYPE_NONE:
                    break;
            }
        }
    }

    ENetHost* host_ = nullptr;
    // A deque, because ENet's peers and the callers keep pointers to them.
    std::deque<End> ends_;
    // Only a client has one.
    std::optional<ENetAddress> server_;
};

UdpServer::UdpServer(std::uint16_t port, Reach reach) {
    ENetAddress listen_on{};
    listen_on.host = reach == Reach::ThisComputer ? ENET_HOST_TO_NET_32(0x7F000001u) : ENET_HOST_ANY;  // 127.0.0.1
    listen_on.port = port;
    host_ = std::make_unique<UdpHost>(&listen_on, kMaxClients);
}

UdpServer::~UdpServer() = default;

std::uint16_t UdpServer::port() const {
    return host_->port();
}

std::vector<Link*> UdpServer::links() {
    return host_->links();
}

UdpClient::UdpClient(const std::string& address, std::uint16_t port) : host_(std::make_unique<UdpHost>(nullptr, 1)) {
    host_->keep_connected_to(resolve(address, port));
}

UdpClient::~UdpClient() = default;

Link& UdpClient::link() {
    return *host_->links().front();
}

}  // namespace dr::net
