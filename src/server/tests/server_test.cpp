#include "server/server.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <optional>

#include "net/fake_link.h"
#include "net/messages.h"

using namespace dr;

// A default Server has a level without cells, which is empty space.

TEST_CASE("each player steers their own ship and is told which one it is") {
    net::FakeLink first({});
    net::FakeLink second({});
    server::Server server;
    REQUIRE(server::add_player(server, first.server_end()));
    REQUIRE(server::add_player(server, second.server_end()));

    first.client_end().send(net::write_input({.tick = 1, .move = {1.0f, 0.0f, 0.0f}}));
    second.client_end().send(net::write_input({.tick = 1, .move = {0.0f, 1.0f, 0.0f}}));
    server::tick(server);

    const auto snapshot = net::read_snapshot(second.client_end().receive().value());
    REQUIRE(snapshot.has_value());
    CHECK(snapshot->own_ship == 1);
    CHECK(snapshot->state.tick == 1);
    CHECK(snapshot->state.ships[0].position.x > 0.0f);
    CHECK(snapshot->state.ships[1].position.y > 0.0f);
    CHECK(snapshot->state.ships[1].position.x == 0.0f);
}

TEST_CASE("an input that arrives after a newer one is ignored") {
    net::FakeLink link({});
    server::Server server;
    REQUIRE(server::add_player(server, link.server_end()));

    link.client_end().send(net::write_input({.tick = 2, .move = {1.0f, 0.0f, 0.0f}}));
    link.client_end().send(net::write_input({.tick = 1, .move = {-1.0f, 0.0f, 0.0f}}));
    server::tick(server);
    CHECK(server.state.ships[0].position.x > 0.0f);
}

TEST_CASE("when no input arrives, the last one is used again") {
    net::FakeLink link({});
    server::Server server;
    REQUIRE(server::add_player(server, link.server_end()));

    link.client_end().send(net::write_input({.tick = 1, .move = {1.0f, 0.0f, 0.0f}}));
    server::tick(server);
    const float after_one_tick = server.state.ships[0].position.x;
    server::tick(server);
    // Still speeding up, so the second tick covers more ground than the first.
    CHECK(server.state.ships[0].position.x > 2.0f * after_one_tick);
}

TEST_CASE("rubbish from a client is ignored") {
    net::FakeLink link({});
    server::Server server;
    REQUIRE(server::add_player(server, link.server_end()));

    link.client_end().send({});
    link.client_end().send({std::byte{1}, std::byte{2}});
    server::tick(server);
    CHECK(server.state.ships[0].position.x == 0.0f);
}

TEST_CASE("a full server turns a player away") {
    net::FakeLink link({});
    server::Server server;
    for (int i = 0; i < sim::kMaxShips; ++i) {
        REQUIRE(server::add_player(server, link.server_end()));
    }
    CHECK_FALSE(server::add_player(server, link.server_end()));
}
