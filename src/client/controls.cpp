#include "client/controls.h"

#include <cmath>
#include <glm/common.hpp>

#include "sim/tick.h"

namespace dr::client {

namespace {

constexpr float kKeyTurnSpeed = 2.5f;  // rad/s

// How quickly turning by keys reaches the speed asked for, per second. From full speed it is below kKeyTurnRest after
// 0.12 s.
constexpr float kKeyTurnRate = 40.0f;
constexpr float kKeyTurnRest = 0.02f;  // rad/s

float axis(bool negative, bool positive) {
    return (positive ? 1.0f : 0.0f) - (negative ? 1.0f : 0.0f);
}

}  // namespace

ControlsTick make_input(KeyTurn key_turn, const HeldKeys& keys, glm::vec2 mouse_counts,
                        const PlayerSettings& settings) {
    constexpr float kDt = static_cast<float>(sim::kTickSeconds);

    const glm::vec3 wanted =
        kKeyTurnSpeed * glm::vec3{axis(keys.nose_down, keys.nose_up), axis(keys.nose_right, keys.nose_left),
                                  axis(keys.roll_right, keys.roll_left)};
    key_turn.speed = wanted + (key_turn.speed - wanted) * std::exp(-kKeyTurnRate * kDt);
    for (int i = 0; i < 3; ++i) {
        // An exponential never gets there, and any roll at all switches auto-level off.
        if (wanted[i] == 0.0f && std::abs(key_turn.speed[i]) < kKeyTurnRest) {
            key_turn.speed[i] = 0.0f;
        }
    }

    // On the screen Y points down, and turning is positive to the left, so both signs flip.
    const float pitch_sign = settings.invert_mouse_pitch ? 1.0f : -1.0f;
    const glm::vec3 mouse_angle{pitch_sign * mouse_counts.y * settings.mouse_pitch,
                                -mouse_counts.x * settings.mouse_yaw, 0.0f};

    const sim::Input input{
        .move = {axis(keys.left, keys.right), axis(keys.down, keys.up), axis(keys.forward, keys.backward)},
        .turn = key_turn.speed + mouse_angle / kDt,
        .auto_level = settings.auto_level};
    return {.input = input, .key_turn = key_turn};
}

}  // namespace dr::client
