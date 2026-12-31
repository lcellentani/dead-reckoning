// These use real sockets on this computer, so they run in real time.
#include "net/udp_link.h"

#include <doctest/doctest.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace dr;

namespace {

using Reach = net::UdpServer::Reach;

net::Packet numbered(int number) {
    return {static_cast<std::byte>(number), std::byte{99}};
}

struct Arrival {
    std::size_t link = 0;
    net::Packet packet;
};

// Sends the packet again and again until it comes out of one of the links. Gives up after 5 s.
std::optional<Arrival> send_until_it_arrives(net::Link& from, const net::Packet& packet,
                                             const std::vector<net::Link*>& to) {
    for (int i = 0; i < 1000; ++i) {
        from.send(packet);
        // Lets the sender deal with being connected, too.
        from.receive();
        for (std::size_t link = 0; link < to.size(); ++link) {
            if (const auto arrived = to[link]->receive()) {
                return Arrival{.link = link, .packet = *arrived};
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return std::nullopt;
}

void drain(net::Link& link) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    while (link.receive()) {
    }
}

}  // namespace

TEST_CASE("over UDP, packets reach the server and come back, and each client has its own link") {
    net::UdpServer server(0, Reach::ThisComputer);
    net::UdpClient first("127.0.0.1", server.port());
    net::UdpClient second("localhost", server.port());

    const auto from_first = send_until_it_arrives(first.link(), numbered(1), server.links());
    REQUIRE(from_first.has_value());
    CHECK(from_first->packet == numbered(1));
    drain(*server.links()[from_first->link]);

    const auto from_second = send_until_it_arrives(second.link(), numbered(2), server.links());
    REQUIRE(from_second.has_value());
    CHECK(from_second->packet == numbered(2));
    CHECK(from_second->link != from_first->link);

    const auto answer = send_until_it_arrives(*server.links()[from_second->link], numbered(3), {&second.link()});
    REQUIRE(answer.has_value());
    CHECK(answer->packet == numbered(3));
    CHECK_FALSE(first.link().receive().has_value());
}

TEST_CASE("a link without anyone at the other end loses what is sent, and does not wait") {
    net::UdpServer server(0, Reach::ThisComputer);
    server.links().front()->send(numbered(1));
    CHECK_FALSE(server.links().front()->receive().has_value());
}

TEST_CASE("a client finds the server again after it was started anew") {
    auto server = std::make_unique<net::UdpServer>(std::uint16_t{0}, Reach::ThisComputer);
    const std::uint16_t port = server->port();
    net::UdpClient client("127.0.0.1", port);
    REQUIRE(send_until_it_arrives(client.link(), numbered(1), server->links()).has_value());

    server.reset();
    server = std::make_unique<net::UdpServer>(port, Reach::ThisComputer);
    CHECK(send_until_it_arrives(client.link(), numbered(2), server->links()).has_value());
}

TEST_CASE("what a client sends right before it goes still arrives") {
    net::UdpServer server(0, Reach::ThisComputer);
    auto client = std::make_unique<net::UdpClient>("127.0.0.1", server.port());
    const auto first = send_until_it_arrives(client->link(), numbered(1), server.links());
    REQUIRE(first.has_value());
    drain(*server.links()[first->link]);

    client->link().send(numbered(2));
    client.reset();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK(server.links()[first->link]->receive() == numbered(2));
}

TEST_CASE("a port that is taken, or a name that does not exist, is reported") {
    net::UdpServer server(0, Reach::ThisComputer);
    CHECK_THROWS_AS(net::UdpServer(server.port(), Reach::ThisComputer), std::runtime_error);
    CHECK_THROWS_AS(net::UdpClient("no-such-computer.invalid", 1), std::runtime_error);
}
