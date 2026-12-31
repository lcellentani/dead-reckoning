#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <vector>

#include "world/level.h"

namespace dr::render {

// Matches VertexInput in shaders/surface.hlsl.
struct SurfaceVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    // Metres across the face. A line is drawn at every whole number.
    glm::vec2 grid;
};

// Adds the triangles of one face, visible from the side its normal points to.
void append_face(std::vector<SurfaceVertex>& vertices, const world::Face& face);

// Three vertices per triangle, counter-clockwise from the side you can see. No index buffer: there is little to save,
// because corners that share a position differ in normal and colour.
std::vector<SurfaceVertex> make_level_mesh(const world::Level& level);

}  // namespace dr::render
