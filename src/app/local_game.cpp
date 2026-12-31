#include "app/local_game.h"

#include "sim/tick.h"

namespace dr::app {

LocalGame::LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings) : link_(link_settings) {
    server_.level = level;
    server::add_link(server_, link_.server_end());
    client_.level = level;
}

void LocalGame::tick(const sim::Input& input, const client::PlayerSettings& settings) {
    link_.advance(sim::kTickSeconds);

    // In this order, a link with no latency gets the input there and the result back within the same tick.
    client::send_tick(client_, input, link_.client_end());
    server::tick(server_);
    client::receive_tick(client_, input, settings, link_.client_end());
}

}  // namespace dr::app
