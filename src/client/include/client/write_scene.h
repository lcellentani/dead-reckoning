#pragma once

#include "net/messages.h"
#include "scene/scene.h"

namespace dr::client {

// What the player should see, given a snapshot. The camera sits in the player's own ship.
scene::Scene write_scene(const net::Snapshot& snapshot);

}  // namespace dr::client
