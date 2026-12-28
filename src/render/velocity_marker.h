#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace dr::render {

struct MarkerPlace {
    // Pixels from the top left. Always on the screen.
    glm::vec2 point;
    // Zero if the ship is flying towards `point`. Otherwise it is flying towards something off the screen, `point` is
    // at the edge, and this unit vector says which way to look for it.
    glm::vec2 outwards;
};

// Where to draw the velocity marker for a ship that flies in this world-space direction, which must not be zero.
//
// It moves without jumps as the direction changes, also from the screen to the edge and round behind the camera.
MarkerPlace place_velocity_marker(glm::vec3 direction, const glm::mat4& clip_from_world, glm::vec2 screen_size);

}  // namespace dr::render
