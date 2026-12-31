#include "client/session.h"

#include <doctest/doctest.h>

#include "client/write_scene.h"
#include "net/fake_link.h"

using namespace dr;

TEST_CASE("inputs are numbered from 1, and a Join goes with each until the server has answered") {
    net::FakeLink link({});
    client::Session session{.join_id = 77};
    for (const std::uint32_t tick : {1u, 2u}) {
        client::send_input(session, {}, link.client_end());
        CHECK(net::read_join(link.server_end().receive().value())->id == 77);
        CHECK(net::read_input(link.server_end().receive().value())->tick == tick);
    }
    link.server_end().send(net::write_snapshot({}));
    client::receive_snapshots(session, link.client_end());
    client::send_input(session, {}, link.client_end());
    CHECK(net::read_input(link.server_end().receive().value())->tick == 3);
    CHECK_FALSE(link.server_end().receive().has_value());
}

TEST_CASE("a refused client stops asking") {
    net::FakeLink link({});
    client::Session session;
    link.server_end().send(net::write_refusal({.reason = net::Refusal::Reason::DifferentVersion}));
    client::receive_snapshots(session, link.client_end());
    REQUIRE(session.refusal.has_value());
    client::send_input(session, {}, link.client_end());
    CHECK_FALSE(link.server_end().receive().has_value());
}

TEST_CASE("after 5 s without a snapshot, a client joins again as a new player") {
    net::FakeLink link({});
    client::Session session{.join_id = 77, .input_tick = 1000};
    link.server_end().send(net::write_snapshot({}));
    for (int i = 0; i < net::kGoneAfterTicks; ++i) {
        client::receive_snapshots(session, link.client_end());
        CHECK(session.snapshot.has_value());
    }
    client::receive_snapshots(session, link.client_end());
    CHECK_FALSE(session.snapshot.has_value());
    CHECK(session.join_id == 78);
    // An input from before may still be on its way, so the numbers must not start again.
    CHECK(session.input_tick == 1000);
}

TEST_CASE("a snapshot that arrives after a newer one is ignored") {
    net::FakeLink link({});
    client::Session session;
    for (const std::uint32_t tick : {5u, 7u, 6u}) {
        net::Snapshot snapshot;
        snapshot.state.tick = tick;
        link.server_end().send(net::write_snapshot(snapshot));
    }
    client::receive_snapshots(session, link.client_end());
    REQUIRE(session.snapshot.has_value());
    CHECK(session.snapshot->state.tick == 7);
}

TEST_CASE("the scene has the camera in the player's own ship, and lists only the other ships") {
    net::Snapshot snapshot;
    snapshot.state.ships[2] = {.active = true, .position = {2.0f, 0.0f, 0.0f}};
    snapshot.state.ships[5] = {.active = true, .position = {5.0f, 0.0f, 0.0f}};
    snapshot.own_ship = 2;

    const scene::Scene scene = client::write_scene(snapshot);
    CHECK(scene.camera.position.x == 2.0f);
    REQUIRE(scene.ships.size() == 1);
    CHECK(scene.ships[0].id == 5);
    CHECK(scene.ships[0].pose.position.x == 5.0f);
}
