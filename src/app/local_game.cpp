#include "app/local_game.h"

#include <cstddef>
#include <utility>

#include "client/write_hud.h"
#include "client/write_scene.h"
#include "sim/tick.h"

namespace dr::app {

LocalGame::LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings)
    : link_(link_settings), client_level_(level) {
    server_.level = level;
    server::add_player(server_, link_.server_end());
}

void LocalGame::tick(const sim::Input& input, const client::PlayerSettings& settings) {
    link_.advance(sim::kTickSeconds);

    // In this order, a link with no latency gets the input there and the result back within the same tick.
    client::send_input(session_, input, link_.client_end());
    server::tick(server_);
    client::receive_snapshots(session_, link_.client_end());

    if (session_.snapshot) {
        const sim::GameState& state = session_.snapshot->state;
        const sim::Ship& own_ship = state.ships[static_cast<std::size_t>(session_.snapshot->own_ship)];
        client::update(meter_, input, own_ship, state);
        scene::Scene scene = client::write_scene(*session_.snapshot);
        scene.hud = client::write_hud(own_ship, state.flight, meter_, settings, client_level_);
        scene.cell_view = settings.cell_view;
        scene::push(scenes_, std::move(scene));
    }
}

}  // namespace dr::app
