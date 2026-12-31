// These use real sockets on this computer, so they run in real time.
#include "app/remote_game.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <thread>

#include "server/server.h"

using namespace dr;

namespace {

struct RemoteServer {
    RemoteServer() {
        for (net::Link* const link : udp.links()) {
            server::add_link(server, *link);
        }
    }

    [[nodiscard]] auto ship_count() const { return std::ranges::count(server.state.ships, true, &sim::Ship::active); }

    net::UdpServer udp{0, net::UdpServer::Reach::ThisComputer};
    server::Server server;
};

std::string message(const app::Game& game) {
    return game.scenes().latest ? game.scenes().latest->hud.message : "";
}

}  // namespace

TEST_CASE("over UDP two players join, one quits and comes back, and the other flies on and reads about it") {
    constexpr sim::Input kForward{.move = {0.0f, 0.0f, -1.0f}};
    RemoteServer remote;
    app::RemoteGame first({}, "127.0.0.1", remote.udp.port());
    std::unique_ptr<app::RemoteGame> second;

    // Runs everything until the condition holds. Gives up after about 5 s.
    const auto run_until = [&](const std::function<bool()>& condition) {
        for (int i = 0; i < 1000 && !condition(); ++i) {
            first.tick(kForward, {});
            if (second) {
                second->tick({}, {});
            }
            server::tick(remote.server);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return condition();
    };
    REQUIRE(run_until([&] { return remote.ship_count() == 1 && message(first).empty(); }));

    second = std::make_unique<app::RemoteGame>(world::Level{}, "127.0.0.1", remote.udp.port());
    REQUIRE(run_until([&] { return first.scenes().latest->ships.size() == 1 && message(*second).empty(); }));

    second.reset();
    // Far sooner than the timeout of 300 ticks.
    const auto tick_of_leaving = remote.server.state.tick;
    REQUIRE(run_until([&] { return message(first) == "Player 2 left\n"; }));
    CHECK(remote.server.state.tick - tick_of_leaving < 20);
    CHECK(first.scenes().latest->ships.empty());

    second = std::make_unique<app::RemoteGame>(world::Level{}, "127.0.0.1", remote.udp.port());
    REQUIRE(run_until([&] { return first.scenes().latest->ships.size() == 1; }));

    const float before = first.scenes().latest->camera.position.z;
    const auto tick_before = remote.server.state.tick;
    run_until([&] { return remote.server.state.tick >= tick_before + 30; });
    CHECK(first.scenes().latest->camera.position.z < before);
}
