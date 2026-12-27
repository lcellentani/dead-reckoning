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

// Call once per tick. Uses up this tick's share of the mouse motion; the arguments are as in take_mouse_motion().
sim::Input take_input(DeviceInput& devices, int ticks_due, float fraction);

}  // namespace dr::client
