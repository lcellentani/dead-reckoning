#include "client/player_settings.h"

#include <algorithm>

namespace dr::client {

void adjust(Adjustment adjustment, sim::Flight& flight, PlayerSettings& settings) {
    constexpr float kTopSpeedStep = 1.0f;  // m/s
    constexpr float kDragStep = 0.1f;      // per second
    constexpr float kMouseFactor = 1.1f;

    // Without drag a ship never stops, and never reaches a top speed either.
    const auto change_drag = [&](float step) { flight.drag = std::clamp(flight.drag + step, 0.5f, 10.0f); };
    const auto change_top_speed = [&](float step) {
        flight.top_speed = std::clamp(flight.top_speed + step, 1.0f, 60.0f);
    };

    switch (adjustment) {
        case Adjustment::TopSpeedDown:
            change_top_speed(-kTopSpeedStep);
            break;
        case Adjustment::TopSpeedUp:
            change_top_speed(kTopSpeedStep);
            break;
        case Adjustment::DragDown:
            change_drag(-kDragStep);
            break;
        case Adjustment::DragUp:
            change_drag(kDragStep);
            break;
        case Adjustment::MouseYawDown:
            settings.mouse_yaw /= kMouseFactor;
            break;
        case Adjustment::MouseYawUp:
            settings.mouse_yaw *= kMouseFactor;
            break;
        case Adjustment::MousePitchDown:
            settings.mouse_pitch /= kMouseFactor;
            break;
        case Adjustment::MousePitchUp:
            settings.mouse_pitch *= kMouseFactor;
            break;
        case Adjustment::ToggleInvertMousePitch:
            settings.invert_mouse_pitch = !settings.invert_mouse_pitch;
            break;
        case Adjustment::ToggleAutoLevel:
            settings.auto_level = !settings.auto_level;
            break;
        case Adjustment::ToggleVelocityMarker:
            settings.velocity_marker = !settings.velocity_marker;
            break;
        case Adjustment::ToggleCellView:
            settings.cell_view = !settings.cell_view;
            break;
        case Adjustment::RestoreDefaults:
            flight = {};
            settings.mouse_yaw = PlayerSettings{}.mouse_yaw;
            settings.mouse_pitch = PlayerSettings{}.mouse_pitch;
            break;
    }
}

}  // namespace dr::client
