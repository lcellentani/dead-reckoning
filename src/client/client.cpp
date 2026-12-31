#include "client/client.h"

#include <cstddef>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

#include "client/write_hud.h"
#include "client/write_scene.h"

namespace dr::client {

namespace {

std::string explain(const net::Refusal& refusal) {
    switch (refusal.reason) {
        case net::Refusal::Reason::ServerFull:
            return "The server is full.";
        case net::Refusal::Reason::DifferentVersion: {
            char text[120];
            std::snprintf(text, sizeof text,
                          "The server was built from another version of the game.\nServer: %08x   This game: %08x",
                          refusal.server_version, net::game_version());
            return text;
        }
    }
    return "";
}

// What to show while there is no game to show: the empty small room, and why.
scene::Scene write_waiting_scene(const Session& session, const world::Level& level) {
    const world::SpawnSpot& spot = level.spawn_spots.front();
    scene::Scene scene;
    scene.camera = {.position = spot.position, .orientation = spot.orientation};
    scene.hud.message = session.refusal ? explain(*session.refusal) : "Looking for the server...";
    return scene;
}

}  // namespace

std::optional<sim::Ship> own_ship(const Client& client) {
    const std::optional<net::Snapshot>& snapshot = client.session.snapshot;
    if (!snapshot) {
        return std::nullopt;
    }
    return snapshot->state.ships[static_cast<std::size_t>(snapshot->own_ship)];
}

void send_tick(Client& client, const sim::Input& input, net::Link& link) {
    send_input(client.session, input, link);
}

void receive_tick(Client& client, const sim::Input& input, const PlayerSettings& settings, net::Link& link) {
    const std::optional<net::Snapshot> before = client.session.snapshot;
    receive_snapshots(client.session, link);
    const std::optional<net::Snapshot>& snapshot = client.session.snapshot;
    update(client.notices, before, snapshot);

    if (!snapshot) {
        scene::push(client.scenes, write_waiting_scene(client.session, client.level));
        return;
    }
    const sim::Ship ship = own_ship(client).value();
    update(client.meter, input, ship, snapshot->state);

    scene::Scene scene = write_scene(*snapshot);
    scene.hud = write_hud(ship, snapshot->state.flight, client.meter, settings, client.level);
    for (const Notice& notice : client.notices) {
        scene.hud.message += notice.text + "\n";
    }
    scene.cell_view = settings.cell_view;
    scene::push(client.scenes, std::move(scene));
}

}  // namespace dr::client
