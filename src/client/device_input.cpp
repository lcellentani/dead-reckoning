#include "client/device_input.h"

#include <SDL3/SDL.h>

#include <algorithm>

#include "client/window.h"

namespace dr::client {

namespace {

struct FlyingKey {
    SDL_Scancode key;
    bool HeldKeys::* action;
};

struct TuningKey {
    SDL_Scancode key;
    Adjustment adjustment;
};

// Scancodes name a place on the keyboard, not a letter, so WASD is in the same place on every layout.
constexpr FlyingKey kFlyingKeys[] = {
    {SDL_SCANCODE_W, &HeldKeys::forward},      {SDL_SCANCODE_S, &HeldKeys::backward},
    {SDL_SCANCODE_A, &HeldKeys::left},         {SDL_SCANCODE_D, &HeldKeys::right},
    {SDL_SCANCODE_SPACE, &HeldKeys::up},       {SDL_SCANCODE_LCTRL, &HeldKeys::down},
    {SDL_SCANCODE_UP, &HeldKeys::nose_up},     {SDL_SCANCODE_DOWN, &HeldKeys::nose_down},
    {SDL_SCANCODE_LEFT, &HeldKeys::nose_left}, {SDL_SCANCODE_RIGHT, &HeldKeys::nose_right},
    {SDL_SCANCODE_Q, &HeldKeys::roll_left},    {SDL_SCANCODE_E, &HeldKeys::roll_right},
};

// The same keys are listed on the screen, in write_hud.cpp.
constexpr TuningKey kTuningKeys[] = {
    {SDL_SCANCODE_1, Adjustment::TopSpeedDown},
    {SDL_SCANCODE_2, Adjustment::TopSpeedUp},
    {SDL_SCANCODE_3, Adjustment::DragDown},
    {SDL_SCANCODE_4, Adjustment::DragUp},
    {SDL_SCANCODE_5, Adjustment::MouseYawDown},
    {SDL_SCANCODE_6, Adjustment::MouseYawUp},
    {SDL_SCANCODE_7, Adjustment::MousePitchDown},
    {SDL_SCANCODE_8, Adjustment::MousePitchUp},
    {SDL_SCANCODE_I, Adjustment::ToggleInvertMousePitch},
    {SDL_SCANCODE_L, Adjustment::ToggleAutoLevel},
    {SDL_SCANCODE_V, Adjustment::ToggleVelocityMarker},
    {SDL_SCANCODE_C, Adjustment::ToggleCellView},
    {SDL_SCANCODE_0, Adjustment::RestoreDefaults},
};

void set_key(DeviceInput& devices, SDL_Scancode key, bool down) {
    const auto* flying = std::ranges::find(kFlyingKeys, key, &FlyingKey::key);
    if (flying != std::end(kFlyingKeys)) {
        devices.keys.*(flying->action) = down;
    }
}

void press_key(DeviceInput& devices, SDL_Scancode key) {
    set_key(devices, key, true);
    const auto* tuning = std::ranges::find(kTuningKeys, key, &TuningKey::key);
    if (tuning != std::end(kTuningKeys)) {
        devices.adjustments.push_back(tuning->adjustment);
    }
    if (key == SDL_SCANCODE_ESCAPE) {
        devices.quit_requested = true;
    }
}

}  // namespace

void collect_events(DeviceInput& devices, Window& window) {
    devices.adjustments.clear();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                devices.quit_requested = true;
                break;
            case SDL_EVENT_KEY_DOWN:
                // Holding a key down repeats this event.
                if (!event.key.repeat) {
                    press_key(devices, event.key.scancode);
                }
                break;
            case SDL_EVENT_KEY_UP:
                set_key(devices, event.key.scancode, false);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                // Without the capture this is the ordinary cursor passing over the window.
                if (window.mouse_captured()) {
                    devices.mouse.this_frame += glm::vec2{event.motion.xrel, event.motion.yrel};
                }
                break;
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                window.capture_mouse(true);
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                window.capture_mouse(false);
                devices.keys = {};
                devices.mouse = {};
                break;
            default:
                break;
        }
    }
}

}  // namespace dr::client
