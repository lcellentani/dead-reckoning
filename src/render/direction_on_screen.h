#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <optional>

namespace dr::render {

// Where on the screen a world-space direction leads to, in pixels from the top left. This is the point the camera would
// see grow without moving if it flew that way. Nothing if it is behind the camera. It can lie outside the screen.
std::optional<glm::vec2> direction_on_screen(glm::vec3 direction, const glm::mat4& clip_from_world,
                                             glm::vec2 screen_size);

}  // namespace dr::render
