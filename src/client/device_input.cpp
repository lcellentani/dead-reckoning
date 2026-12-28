#include "client/device_input.h"

#include <SDL3/SDL.h>

#include "client/mouse_motion.h"
#include "sim/tick.h"

namespace dr::client {

namespace {

// Radians per count of mouse motion: 0.047 degrees.
constexpr float kMouseSensitivity = 0.00082f;
constexpr float kKeyTurnSpeed = 2.5f;  // rad/s

// -1, 0 or 1.
float key_axis(SDL_Scancode negative, SDL_Scancode positive) {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    return (keys[positive] ? 1.0f : 0.0f) - (keys[negative] ? 1.0f : 0.0f);
}

}  // namespace

void collect_events(DeviceInput& devices) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            devices.quit_requested = true;
        } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
            devices.quit_requested = true;
        } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
            devices.mouse_motion += glm::vec2{event.motion.xrel, event.motion.yrel};
        }
    }
}

sim::Input take_input(DeviceInput& devices, int ticks_due, float fraction) {
    // Screen Y points down and turning is positive to the left, so both signs flip.
    const glm::vec2 mouse_turn = -take_mouse_motion(devices.mouse_motion, ticks_due, fraction) * kMouseSensitivity /
                                 static_cast<float>(sim::kTickSeconds);

    sim::Input input;
    input.move.x = key_axis(SDL_SCANCODE_A, SDL_SCANCODE_D);
    input.move.y = key_axis(SDL_SCANCODE_LCTRL, SDL_SCANCODE_SPACE);
    input.move.z = key_axis(SDL_SCANCODE_W, SDL_SCANCODE_S);
    input.turn.x = kKeyTurnSpeed * key_axis(SDL_SCANCODE_DOWN, SDL_SCANCODE_UP) + mouse_turn.y;
    input.turn.y = kKeyTurnSpeed * key_axis(SDL_SCANCODE_RIGHT, SDL_SCANCODE_LEFT) + mouse_turn.x;
    input.turn.z = kKeyTurnSpeed * key_axis(SDL_SCANCODE_E, SDL_SCANCODE_Q);
    return input;
}

}  // namespace dr::client
