#pragma once

#include <optional>

#include "scene/scene.h"

namespace dr::scene {

// The last two Scenes. Older ones are never needed, so falling behind costs nothing: just push more.
struct SceneHistory {
    std::optional<Scene> previous;
    std::optional<Scene> latest;
};

void push(SceneHistory& history, Scene scene);

// The picture `fraction` of the way from the previous Scene to the latest, 0..1. A display rarely refreshes exactly
// on a tick, and without this, motion would jump by whole ticks and stutter.
//
// It runs up to one tick behind the latest Scene. The alternative is guessing ahead, which overshoots at every turn.
//
// A ship that is only in the latest Scene has just appeared, so it is shown where it is. One that is only in the
// previous Scene is gone. Needs at least one Scene to have been pushed.
Scene blend(const SceneHistory& history, float fraction);

}  // namespace dr::scene
