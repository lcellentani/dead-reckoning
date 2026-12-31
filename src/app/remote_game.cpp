#include "app/remote_game.h"

#include <random>

namespace dr::app {

RemoteGame::RemoteGame(const world::Level& level, const std::string& address, std::uint16_t port)
    : udp_(address, port) {
    client_.level = level;
    client_.session.join_id = std::random_device{}();
}

RemoteGame::~RemoteGame() {
    client::leave(client_.session, udp_.link());
}

void RemoteGame::tick(const sim::Input& input, const client::PlayerSettings& settings) {
    client::send_tick(client_, input, udp_.link());
    client::receive_tick(client_, input, settings, udp_.link());
}

}  // namespace dr::app
