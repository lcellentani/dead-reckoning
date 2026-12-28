#include "client/write_hud.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <iterator>
#include <string>
#include <vector>

#include "world/collision.h"

namespace dr::client {

namespace {

std::string describe_cell(const world::Level& level, glm::vec3 position) {
    const int index = world::cell_at(level, position);
    if (index < 0) {
        return "";
    }
    const std::vector<world::Face>& faces = level.cells[static_cast<std::size_t>(index)].faces;
    const auto walls = std::ranges::count(faces, world::kWall, &world::Face::portal_to);
    const auto portals = std::ssize(faces) - walls;
    return "\ncell " + std::to_string(index) + ": " + std::to_string(walls) + " walls, " + std::to_string(portals) +
           " portals\n";
}

}  // namespace

scene::Hud write_hud(const sim::Ship& ship, const sim::Flight& flight, const FlightMeter& meter,
                     const PlayerSettings& settings, const world::Level& level) {
    const auto on_off = [](bool on) { return on ? "on" : "off"; };
    char text[700];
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
                  "V    velocity marker  %s\n"
                  "C    cell view        %s\n",
                  glm::length(ship.velocity), meter.glide_metres, meter.glide_seconds, flight.top_speed, flight.drag,
                  glm::degrees(settings.mouse_yaw), glm::degrees(settings.mouse_pitch),
                  on_off(settings.invert_mouse_pitch), on_off(settings.auto_level), on_off(settings.velocity_marker),
                  on_off(settings.cell_view));

    // Fades out while the ship comes to rest, and is gone once it counts as stopped.
    constexpr float kFullOpacityShare = 0.1f;
    const float share_of_top_speed = glm::length(ship.velocity) / flight.top_speed;
    const float opacity =
        glm::clamp((share_of_top_speed - kStoppedShare) / (kFullOpacityShare - kStoppedShare), 0.0f, 1.0f);
    return {.crosshair = true,
            .velocity = ship.velocity,
            .velocity_marker_opacity = settings.velocity_marker ? opacity : 0.0f,
            .text = settings.cell_view ? text + describe_cell(level, ship.position) : text};
}

}  // namespace dr::client
