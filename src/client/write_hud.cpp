#include "client/write_hud.h"

#include <cstdio>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

namespace dr::client {

scene::Hud write_hud(const sim::Ship& ship, const sim::Flight& flight, const FlightMeter& meter,
                     const PlayerSettings& settings) {
    const auto on_off = [](bool on) { return on ? "on" : "off"; };
    char text[600];
    std::snprintf(text, sizeof text,
                  "speed       %5.1f m/s\n"
                  "last glide  %5.1f m in %.2f s\n"
                  "\n"
                  "1 2  top speed        %.0f m/s\n"
                  "3 4  drag             %.1f /s\n"
                  "5 6  mouse yaw        %.3f deg/count\n"
                  "7 8  mouse pitch      %.3f deg/count\n"
                  "0    defaults\n"
                  "\n"
                  "I    invert pitch     %s\n"
                  "L    auto-level       %s\n"
                  "V    velocity marker  %s\n",
                  glm::length(ship.velocity), meter.glide_metres, meter.glide_seconds, flight.top_speed, flight.drag,
                  glm::degrees(settings.mouse_yaw), glm::degrees(settings.mouse_pitch),
                  on_off(settings.invert_mouse_pitch), on_off(settings.auto_level), on_off(settings.velocity_marker));

    const bool show_marker = settings.velocity_marker && !is_stopped(ship, flight);
    return {.crosshair = true, .velocity = show_marker ? ship.velocity : glm::vec3{0.0f}, .text = text};
}

}  // namespace dr::client
