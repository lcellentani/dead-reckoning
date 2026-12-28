#include "../direction_on_screen.h"

#include <doctest/doctest.h>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

using namespace dr;

namespace {

constexpr glm::vec2 kScreen{1600.0f, 900.0f};

// A camera somewhere in the world, looking along -Z.
glm::mat4 clip_from_world() {
    return glm::perspective(glm::radians(60.0f), kScreen.x / kScreen.y, 0.05f, 500.0f) *
           glm::translate(glm::mat4(1.0f), {-30.0f, 7.0f, 120.0f});
}

}  // namespace

TEST_CASE("flying straight ahead leads to the middle of the screen") {
    const auto point = render::direction_on_screen({0.0f, 0.0f, -3.0f}, clip_from_world(), kScreen);
    REQUIRE(point.has_value());
    CHECK(glm::distance(*point, 0.5f * kScreen) < 0.01f);
}

TEST_CASE("right is right, up is up, and the edge of the view is the edge of the screen") {
    const auto right = render::direction_on_screen({1.0f, 0.0f, -5.0f}, clip_from_world(), kScreen);
    CHECK(right.value().x > 0.5f * kScreen.x);
    // Half of the 60 degrees that are visible from top to bottom.
    const auto top =
        render::direction_on_screen({0.0f, glm::tan(glm::radians(30.0f)), -1.0f}, clip_from_world(), kScreen);
    CHECK(top.value().y == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("flying backwards or straight sideways leads nowhere on the screen") {
    CHECK_FALSE(render::direction_on_screen({0.0f, 0.0f, 1.0f}, clip_from_world(), kScreen));
    CHECK_FALSE(render::direction_on_screen({1.0f, 0.0f, 0.1f}, clip_from_world(), kScreen));
}
