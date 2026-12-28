#include "scene/scene_history.h"

#include <algorithm>
#include <glm/common.hpp>
#include <utility>

namespace dr::scene {

namespace {

Pose blend(const Pose& from, const Pose& to, float fraction) {
    return {.position = glm::mix(from.position, to.position, fraction),
            .orientation = glm::normalize(glm::slerp(from.orientation, to.orientation, fraction))};
}

}  // namespace

void push(SceneHistory& history, Scene scene) {
    history.previous = std::move(history.latest);
    history.latest = std::move(scene);
}

Scene blend(const SceneHistory& history, float fraction) {
    Scene result = history.latest.value();
    if (!history.previous) {
        return result;
    }
    const Scene& previous = *history.previous;
    result.camera = blend(previous.camera, result.camera, fraction);
    result.hud.velocity = glm::mix(previous.hud.velocity, result.hud.velocity, fraction);
    result.hud.velocity_marker_opacity =
        glm::mix(previous.hud.velocity_marker_opacity, result.hud.velocity_marker_opacity, fraction);
    for (SceneShip& ship : result.ships) {
        const auto before = std::ranges::find(previous.ships, ship.id, &SceneShip::id);
        if (before != previous.ships.end()) {
            ship.pose = blend(before->pose, ship.pose, fraction);
        }
    }
    return result;
}

}  // namespace dr::scene
