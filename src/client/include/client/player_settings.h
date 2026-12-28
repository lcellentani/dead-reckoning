#pragma once

#include <glm/trigonometric.hpp>

#include "sim/game_state.h"

namespace dr::client {

// What this player can set for themselves. The server knows nothing about it.
struct PlayerSettings {
    // Radians per count of mouse motion.
    float mouse_yaw = glm::radians(0.047f);
    float mouse_pitch = glm::radians(0.047f);
    // Off: moving the mouse forward raises the nose.
    bool invert_mouse_pitch = false;
    bool auto_level = false;
    bool velocity_marker = false;
    bool cell_view = false;
};

// One press of a tuning key.
enum class Adjustment {
    TopSpeedDown,
    TopSpeedUp,
    DragDown,
    DragUp,
    MouseYawDown,
    MouseYawUp,
    MousePitchDown,
    MousePitchUp,
    ToggleInvertMousePitch,
    ToggleAutoLevel,
    ToggleVelocityMarker,
    ToggleCellView,
    // The flight values and the mouse sensitivity. The switches stay as they are.
    RestoreDefaults,
};

void adjust(Adjustment adjustment, sim::Flight& flight, PlayerSettings& settings);

}  // namespace dr::client
