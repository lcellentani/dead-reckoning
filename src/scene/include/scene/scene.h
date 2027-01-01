#pragma once

#include <cstdint>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <string>
#include <vector>

// scene: the handover between the game and the picture.
//
// Owns: what a Scene contains, the last two of them, and blending them.
// Does not own: where a Scene comes from (`client` writes one per tick) or how it is drawn (`render`).
// The two sides run at different rates and know nothing about each other. See decision 14.
//
// Start reading here, then scene_history.h.

namespace dr::scene {

struct Pose {
    glm::vec3 position{0.0f};
    // From the object's space to world space. Unit length.
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
};

struct SceneShip {
    // The same ship has the same id in every Scene. That is how blending finds it in the previous one.
    std::uint32_t id = 0;
    Pose pose;
};

// What is drawn flat over the picture.
struct Hud {
    // In the middle of the screen, which is where the nose points.
    bool crosshair = false;
    // Where the camera's ship is going, in world space.
    glm::vec3 velocity{0.0f};
    // How strongly the marker for that velocity is drawn: 0 is not at all, 1 is fully. write_hud() in `client` decides
    // it.
    float velocity_marker_opacity = 0.0f;
    // In the top left corner.
    std::string text;
    // For the player to read now: in the middle, near the top.
    std::string message{};
};

// Everything visible that can change, as it should appear at one tick.
struct Scene {
    // Where the player's own ship is. write_scene() in `client` sets it.
    Pose camera;
    // The ships to draw. The one the camera sits in is not among them.
    std::vector<SceneShip> ships;
    // Show how the level is cut into cells, instead of its own colours.
    bool cell_view = false;
    Hud hud{};
};

}  // namespace dr::scene
