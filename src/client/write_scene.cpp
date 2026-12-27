#include "client/write_scene.h"

#include <cstdint>

namespace dr::client {

scene::Scene write_scene(const net::Snapshot& snapshot) {
    scene::Scene scene;
    int index = 0;
    for (const sim::Ship& ship : snapshot.state.ships) {
        const scene::Pose pose{.position = ship.position, .orientation = ship.orientation};
        if (index == snapshot.own_ship) {
            scene.camera = pose;
        } else if (ship.active) {
            scene.ships.push_back({.id = static_cast<std::uint32_t>(index), .pose = pose});
        }
        ++index;
    }
    return scene;
}

}  // namespace dr::client
