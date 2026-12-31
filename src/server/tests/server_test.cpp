#include "server/server.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <deque>
#include <glm/geometric.hpp>
#include <optional>

#include "net/fake_link.h"
#include "net/messages.h"
#include "sim/tick.h"

using namespace dr;

namespace {

// A server with a link for each player. Its level has no cells, which is empty space, and the players start too far
// apart to bump.
struct Game {
    explicit Game(int link_count) {
        server.level.spawn_spots = {{.position = {0.0f, 0.0f, 0.0f}}, {.position = {0.0f, 0.0f, 1000.0f}}};
        for (int i = 0; i < link_count; ++i) {
            server::add_link(server, links.emplace_back(net::FakeLinkSettings{}).server_end());
        }
    }

    net::Link& client(std::size_t index) { return links.at(index).client_end(); }

    void join(std::size_t index, std::uint32_t id = 1) { client(index).send(net::write_join({.id = id})); }

    [[nodiscard]] const sim::Ship& ship(std::size_t index) const { return server.state.ships.at(index); }

    [[nodiscard]] int ship_count() const {
        return static_cast<int>(std::ranges::count(server.state.ships, true, &sim::Ship::active));
    }

    // A deque, because the server points to the links.
    std::deque<net::FakeLink> links;
    server::Server server;
};

const glm::vec3 kRight{1.0f, 0.0f, 0.0f};

std::optional<net::Snapshot> newest_snapshot(net::Link& link) {
    std::optional<net::Snapshot> newest;
    while (const auto packet = link.receive()) {
        if (const auto snapshot = net::read_snapshot(*packet)) {
            newest = snapshot;
        }
    }
    return newest;
}

}  // namespace

TEST_CASE("each player steers their own ship and is told which one it is") {
    Game game(2);
    game.join(0);
    game.join(1);
    game.client(0).send(net::write_input({.tick = 1, .move = {1.0f, 0.0f, 0.0f}}));
    game.client(1).send(net::write_input({.tick = 1, .move = {0.0f, 1.0f, 0.0f}}));
    server::tick(game.server);

    const auto snapshot = newest_snapshot(game.client(1));
    REQUIRE(snapshot.has_value());
    CHECK(snapshot->own_ship == 1);
    CHECK(snapshot->state.tick == 1);
    CHECK(snapshot->state.ships[0].position.x > 0.0f);
    CHECK(snapshot->state.ships[1].position.y > 0.0f);
    CHECK(snapshot->state.ships[1].position.x == 0.0f);
}

TEST_CASE("an input that arrives after a newer one is ignored") {
    Game game(1);
    game.join(0);
    game.client(0).send(net::write_input({.tick = 2, .move = kRight}));
    game.client(0).send(net::write_input({.tick = 1, .move = -kRight}));
    server::tick(game.server);
    CHECK(game.ship(0).position.x > 0.0f);
}

TEST_CASE("when no input arrives, the last one is used again") {
    Game game(1);
    game.join(0);
    game.client(0).send(net::write_input({.tick = 1, .move = kRight}));
    server::tick(game.server);
    const float after_one_tick = game.ship(0).position.x;
    server::tick(game.server);
    // Still speeding up, so the second tick covers more ground than the first.
    CHECK(game.ship(0).position.x > 2.0f * after_one_tick);
}

TEST_CASE("rubbish from a client is ignored") {
    Game game(1);
    game.join(0);
    game.client(0).send({});
    game.client(0).send({std::byte{1}, std::byte{2}});
    server::tick(game.server);
    CHECK(game.ship(0).position.x == 0.0f);
}

TEST_CASE("nobody has a ship before they join, and joining again and again gives one ship") {
    Game game(1);
    game.client(0).send(net::write_input({.tick = 1, .move = kRight}));
    server::tick(game.server);
    CHECK(game.ship_count() == 0);
    CHECK_FALSE(newest_snapshot(game.client(0)).has_value());

    for (int i = 0; i < 10; ++i) {
        game.join(0);
        game.join(0);
        server::tick(game.server);
        CHECK(game.ship_count() == 1);
    }
}

TEST_CASE("a player who quits is gone in the same tick, and the others are told") {
    Game game(2);
    game.join(0);
    game.join(1);
    server::tick(game.server);
    REQUIRE(game.ship_count() == 2);

    game.client(1).send(net::write_leave({.join_id = 1}));
    server::tick(game.server);
    const auto snapshot = newest_snapshot(game.client(0));
    REQUIRE(snapshot.has_value());
    CHECK(snapshot->state.ships[0].active);
    CHECK_FALSE(snapshot->state.ships[1].active);
    CHECK(snapshot->departures[1] == net::Departure::Left);

    SUBCASE("late copies of their packets do not bring them back") {
        game.join(1);
        game.client(1).send(net::write_input({.tick = 5, .move = kRight}));
        server::tick(game.server);
        CHECK(game.ship_count() == 1);
    }
    SUBCASE("they can join again, and a late copy of their Leave does not throw them out") {
        game.join(1, 2);
        game.client(1).send(net::write_leave({.join_id = 1}));
        server::tick(game.server);
        CHECK(game.ship_count() == 2);
        CHECK(newest_snapshot(game.client(0))->departures[1] == net::Departure::None);
    }
}

TEST_CASE("the ship of a silent player glides to a stop, and flies on when they are back in time") {
    Game game(1);
    game.join(0);
    std::uint32_t input_tick = 0;
    const auto fly = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            game.client(0).send(net::write_input({.tick = ++input_tick, .move = kRight}));
            server::tick(game.server);
        }
    };
    const auto wait = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            server::tick(game.server);
        }
    };
    fly(3 * sim::kTicksPerSecond);
    const float full_speed = game.ship(0).velocity.x;

    // Shorter than 0.25 s: only a few lost packets, so the keys stay held.
    wait(14);
    CHECK(game.ship(0).velocity.x == doctest::Approx(full_speed).epsilon(0.001));
    wait(1);
    CHECK(game.ship(0).velocity.x < 0.98f * full_speed);

    // 4.9 s after the last packet.
    wait(279);
    CHECK(game.ship(0).active);
    CHECK(glm::length(game.ship(0).velocity) < 0.01f);

    fly(3 * sim::kTicksPerSecond);
    CHECK(game.ship(0).velocity.x == doctest::Approx(full_speed).epsilon(0.001));
}

TEST_CASE("after 5 s of silence a player is gone, the others are told, and they come back as a new one") {
    Game game(2);
    game.join(0);
    game.join(1);
    std::uint32_t input_tick = 0;
    const auto wait_without_second_player = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            game.client(0).send(net::write_input({.tick = ++input_tick}));
            server::tick(game.server);
        }
    };
    // The Join itself is the last packet from the second player.
    wait_without_second_player(5 * sim::kTicksPerSecond);
    CHECK(game.ship_count() == 2);
    wait_without_second_player(1);
    CHECK(game.ship_count() == 1);
    CHECK(newest_snapshot(game.client(0))->departures[1] == net::Departure::LostConnection);

    game.client(1).send(net::write_input({.tick = 1, .move = kRight}));
    wait_without_second_player(1);
    CHECK(game.ship_count() == 1);
    game.join(1, 2);
    wait_without_second_player(1);
    CHECK(game.ship_count() == 2);
}

TEST_CASE("a client that starts over replaces the one it was") {
    Game game(1);
    game.join(0);
    game.client(0).send(net::write_input({.tick = 1, .move = kRight}));
    server::tick(game.server);
    REQUIRE(game.ship(0).position.x > 0.0f);

    game.join(0, 2);
    server::tick(game.server);
    CHECK(game.ship_count() == 1);
    CHECK(game.ship(0).position.x == 0.0f);
}

TEST_CASE("a full server refuses, and lets the same client in once there is room") {
    Game game(sim::kMaxShips + 1);
    for (std::size_t i = 0; i <= sim::kMaxShips; ++i) {
        game.join(i);
    }
    server::tick(game.server);
    CHECK(game.ship_count() == sim::kMaxShips);
    const auto refusal = net::read_refusal(game.client(sim::kMaxShips).receive().value());
    REQUIRE(refusal.has_value());
    CHECK(refusal->reason == net::Refusal::Reason::ServerFull);

    game.client(0).send(net::write_leave({.join_id = 1}));
    game.join(sim::kMaxShips);
    server::tick(game.server);
    CHECK(newest_snapshot(game.client(sim::kMaxShips))->own_ship == 0);
}

TEST_CASE("a client of another version is refused, and told which version the server is") {
    Game game(1);
    game.client(0).send(net::write_join({.id = 1, .version = net::game_version() + 1}));
    server::tick(game.server);
    CHECK(game.ship_count() == 0);
    const auto refusal = net::read_refusal(game.client(0).receive().value());
    REQUIRE(refusal.has_value());
    CHECK(refusal->reason == net::Refusal::Reason::DifferentVersion);
    CHECK(refusal->server_version == net::game_version());
}
