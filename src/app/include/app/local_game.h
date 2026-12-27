#pragma once

#include "client/session.h"
#include "net/fake_link.h"
#include "scene/scene_history.h"
#include "server/server.h"
#include "sim/input.h"
#include "world/level.h"

namespace dr::app {

// A server and one client in the same process. They share nothing but the link, so the code is the same as it will be
// with a real network in between.
class LocalGame {
public:
    LocalGame(const world::Level& level, const net::FakeLinkSettings& link_settings);

    // One tick for both sides. The input travels to the server and the new state comes back as a Scene.
    void tick(const sim::Input& input);

    [[nodiscard]] const scene::SceneHistory& scenes() const { return scenes_; }

private:
    net::FakeLink link_;
    server::Server server_;
    client::Session session_;
    scene::SceneHistory scenes_;
};

}  // namespace dr::app
