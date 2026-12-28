#include "../velocity_marker.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

using namespace dr;

namespace {

constexpr glm::vec2 kScreen{1600.0f, 900.0f};

// A camera somewhere in the world, looking along -Z.
render::MarkerPlace place(glm::vec3 direction) {
    const glm::mat4 clip_from_world = glm::perspective(glm::radians(60.0f), kScreen.x / kScreen.y, 0.4f, 500.0f) *
                                      glm::translate(glm::mat4(1.0f), {-30.0f, 7.0f, 120.0f});
    return render::place_velocity_marker(direction, clip_from_world, kScreen);
}

}  // namespace

TEST_CASE("flying straight ahead puts the marker on the crosshair") {
    const render::MarkerPlace marker = place({0.0f, 0.0f, -3.0f});
    CHECK(glm::distance(marker.point, 0.5f * kScreen) < 0.01f);
    CHECK(marker.outwards == glm::vec2{0.0f});
}

TEST_CASE("the marker is where the ship is going: right is right, and up is up") {
    // 15 degrees up, in a view that shows 30 degrees above the middle.
    const render::MarkerPlace up = place({0.0f, std::tan(glm::radians(15.0f)), -1.0f});
    const float expected = 0.5f * kScreen.y * (1.0f - std::tan(glm::radians(15.0f)) / std::tan(glm::radians(30.0f)));
    CHECK(up.point.y == doctest::Approx(expected).epsilon(0.001));
    CHECK(up.outwards == glm::vec2{0.0f});
    CHECK(place({0.3f, 0.0f, -1.0f}).point.x > 0.5f * kScreen.x);
}

TEST_CASE("flying towards something off the screen puts the marker at the edge on that side") {
    const render::MarkerPlace right = place({1.0f, 0.0f, 0.0f});
    CHECK(right.outwards.x == doctest::Approx(1.0f));
    CHECK(right.point.x == doctest::Approx(kScreen.x - 40.0f));
    CHECK(right.point.y == doctest::Approx(0.5f * kScreen.y));
    // Straight back, with a touch of noise on either side, stays at the bottom.
    for (const float noise : {-0.001f, 0.0f, 0.001f}) {
        const render::MarkerPlace back = place({noise, noise, 1.0f});
        CHECK(back.outwards.y > 0.99f);
        CHECK(back.point.y == doctest::Approx(kScreen.y - 40.0f));
    }
}

TEST_CASE("the marker never leaves the screen and never jumps while the direction turns all the way round") {
    for (const float height : {-0.8f, -0.3f, 0.0f, 0.4f, 0.9f}) {
        CAPTURE(height);
        glm::vec2 previous = place({0.0f, height, -1.0f}).point;
        float longest_jump = 0.0f;
        int off_screen = 0;
        for (int i = 1; i <= 36'000; ++i) {
            const float angle = glm::radians(static_cast<float>(i) * 0.01f);
            const glm::vec2 point = place({std::sin(angle), height, -std::cos(angle)}).point;
            off_screen +=
                point.x < 39.0f || point.y < 39.0f || point.x > kScreen.x - 39.0f || point.y > kScreen.y - 39.0f;
            longest_jump = std::max(longest_jump, glm::distance(point, previous));
            previous = point;
        }
        CHECK(off_screen == 0);
        CHECK(longest_jump < 5.0f);
    }
}
