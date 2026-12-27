#include "client/session.h"

#include <doctest/doctest.h>

#include "client/write_scene.h"
#include "net/fake_link.h"

using namespace dr;

TEST_CASE("inputs are numbered from 1") {
    net::FakeLink link({});
    client::Session session;
    client::send_input(session, {}, link.client_end());
    client::send_input(session, {}, link.client_end());
    CHECK(net::read_input(link.server_end().receive().value())->tick == 1);
    CHECK(net::read_input(link.server_end().receive().value())->tick == 2);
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
