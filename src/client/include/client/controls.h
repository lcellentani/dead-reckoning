#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include "client/player_settings.h"
#include "sim/input.h"

namespace dr::client {

// The flying keys that are down. Named after what they do. Which key that is, is in device_input.cpp.
struct HeldKeys {
    bool forward = false;
    bool backward = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool nose_up = false;
    bool nose_down = false;
    bool nose_left = false;
    bool nose_right = false;
    bool roll_left = false;
    bool roll_right = false;
};

// Turning by keys starts and stops softly, over about 0.1 s, or it would feel like a switch. The mouse needs none of
// this: a hand is soft already, and any delay would make aiming worse.
struct KeyTurn {
    glm::vec3 speed{0.0f};  // rad/s, as sim::Input::turn
};

struct ControlsTick {
    sim::Input input;
    // Pass this to make_input for the next tick. If it is dropped, the keys never reach their full turning speed.
    KeyTurn key_turn;
};

// What the player asks for in one tick. `key_turn` is the one that came out of the tick before.
[[nodiscard]] ControlsTick make_input(KeyTurn key_turn, const HeldKeys& keys, glm::vec2 mouse_counts,
                                      const PlayerSettings& settings);

}  // namespace dr::client
