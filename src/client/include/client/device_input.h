#pragma once

#include <glm/vec2.hpp>

#include "sim/input.h"

namespace dr::client {

// What the keyboard and mouse have done. Events arrive once per frame, but inputs are taken once per tick, so mouse
// motion is collected here until a tick uses it.
struct DeviceInput {
    glm::vec2 mouse_motion{0.0f};
    bool quit_requested = false;
};

// Call once per frame.
void collect_events(DeviceInput& devices);

// Call once per tick. Uses up the collected mouse motion.
sim::Input take_input(DeviceInput& devices);

}  // namespace dr::client
