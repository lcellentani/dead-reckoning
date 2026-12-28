#pragma once

#include <vector>

#include "client/controls.h"
#include "client/mouse_motion.h"
#include "client/player_settings.h"

namespace dr::client {

class Window;

// What the keyboard and mouse have done. Events arrive once per frame, but inputs are made once per tick.
struct DeviceInput {
    HeldKeys keys;
    MouseMotion mouse;
    // The tuning keys pressed in this frame.
    std::vector<Adjustment> adjustments;
    bool quit_requested = false;
};

// Call once per frame.
//
// The mouse is captured while the window has the focus. Without the focus, keys and mouse count as let go, so the ship
// glides to a stop.
void collect_events(DeviceInput& devices, Window& window);

}  // namespace dr::client
