#include "app/local_game.h"

#include "client/write_scene.h"
#include "sim/tick.h"

namespace dr::app {

LocalGame::LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings) : link_(link_settings) {
    server_.level = level;
    server::add_player(server_, link_.server_end());
}

void LocalGame::tick(const sim::Input& input) {
    link_.advance(sim::kTickSeconds);

    // In this order, a link with no latency gets the input there and the result back within the same tick.
    client::send_input(session_, input, link_.client_end());
    server::tick(server_);
    client::receive_snapshots(session_, link_.client_end());

    if (session_.snapshot) {
        scene::push(scenes_, client::write_scene(*session_.snapshot));
    }
}

}  // namespace dr::app
