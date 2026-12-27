#include "scene/scene_history.h"

#include <doctest/doctest.h>

#include <cmath>
#include <glm/gtc/constants.hpp>
#include <initializer_list>

using namespace dr;

namespace {

scene::Pose at_x(float x) {
    return {.position = {x, 0.0f, 0.0f}};
}

}  // namespace

TEST_CASE("the first Scene is shown as it is, not blended from the origin") {
    scene::SceneHistory history;
    scene::push(history, {.camera = at_x(10.0f), .ships = {}});
    CHECK(scene::blend(history, 0.0f).camera.position.x == doctest::Approx(10.0f));
}

TEST_CASE("blending uses the last two Scenes, however many were pushed") {
    scene::SceneHistory history;
    for (const float x : {0.0f, 100.0f, 10.0f, 20.0f}) {
        scene::push(history, {.camera = at_x(x), .ships = {}});
    }
    CHECK(scene::blend(history, 0.0f).camera.position.x == doctest::Approx(10.0f));
    CHECK(scene::blend(history, 0.25f).camera.position.x == doctest::Approx(12.5f));
    CHECK(scene::blend(history, 1.0f).camera.position.x == doctest::Approx(20.0f));
}

TEST_CASE("ships are matched by id, not by their place in the list") {
    scene::SceneHistory history;
    scene::push(history, {.camera = {}, .ships = {{.id = 1, .pose = at_x(0.0f)}, {.id = 2, .pose = at_x(100.0f)}}});
    scene::push(history, {.camera = {}, .ships = {{.id = 2, .pose = at_x(102.0f)}, {.id = 3, .pose = at_x(50.0f)}}});

    const scene::Scene blended = scene::blend(history, 0.5f);
    REQUIRE(blended.ships.size() == 2);
    CHECK(blended.ships[0].id == 2);
    CHECK(blended.ships[0].pose.position.x == doctest::Approx(101.0f));
    // Ship 3 has just appeared, so there is nothing to blend from. Ship 1 is gone.
    CHECK(blended.ships[1].id == 3);
    CHECK(blended.ships[1].pose.position.x == doctest::Approx(50.0f));
}

TEST_CASE("turning takes the short way round, even when the two quaternions have opposite signs") {
    const glm::vec3 up{0.0f, 1.0f, 0.0f};
    scene::SceneHistory history;
    scene::push(history, {.camera = {.orientation = glm::angleAxis(0.0f, up)}, .ships = {}});
    // q and -q are the same rotation, but a naive blend between them swings through a full turn.
    scene::push(history, {.camera = {.orientation = -glm::angleAxis(0.2f, up)}, .ships = {}});

    const glm::quat halfway = scene::blend(history, 0.5f).camera.orientation;
    CHECK(std::abs(glm::dot(halfway, glm::angleAxis(0.1f, up))) == doctest::Approx(1.0f));
}
