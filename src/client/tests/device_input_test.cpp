#include "client/device_input.h"

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <doctest/doctest.h>

#include <optional>

#include "client/window.h"

using namespace dr;

namespace {

void push_key(SDL_Scancode key, bool down) {
    SDL_Event event{};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = key;
    event.key.down = down;
    REQUIRE(SDL_PushEvent(&event));
}

void push_focus(bool gained) {
    SDL_Event event{};
    event.type = gained ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
    REQUIRE(SDL_PushEvent(&event));
}

void push_mouse(float x) {
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.xrel = x;
    REQUIRE(SDL_PushEvent(&event));
}

// SDL's dummy driver has no real window, so the test does not take the mouse of whoever runs it.
struct DummyWindow {
    DummyWindow() {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        window.emplace();
        // Drops the events that opening the window caused.
        client::DeviceInput ignored;
        client::collect_events(ignored, *window);
        window->capture_mouse(false);
    }

    std::optional<client::Window> window;
};

}  // namespace

TEST_CASE("forward, strafe, slide, roll and a turn key held together all reach the input") {
    DummyWindow dummy;
    client::DeviceInput devices;
    push_focus(true);
    for (const SDL_Scancode key :
         {SDL_SCANCODE_W, SDL_SCANCODE_D, SDL_SCANCODE_SPACE, SDL_SCANCODE_Q, SDL_SCANCODE_LEFT}) {
        push_key(key, true);
    }
    client::collect_events(devices, *dummy.window);
    const sim::Input input = client::make_input({}, devices.keys, {}, {}).input;
    CHECK(input.move == glm::vec3{1.0f, 1.0f, -1.0f});
    CHECK(input.turn.x == 0.0f);
    CHECK(input.turn.y > 0.0f);
    CHECK(input.turn.z > 0.0f);

    push_key(SDL_SCANCODE_D, false);
    client::collect_events(devices, *dummy.window);
    CHECK(client::make_input({}, devices.keys, {}, {}).input.move == glm::vec3{0.0f, 1.0f, -1.0f});
}

TEST_CASE("the mouse is captured with the focus, and losing the focus lets go of everything") {
    DummyWindow dummy;
    client::DeviceInput devices;

    push_mouse(5.0f);
    client::collect_events(devices, *dummy.window);
    CHECK(devices.mouse.this_frame.x == 0.0f);

    push_focus(true);
    client::collect_events(devices, *dummy.window);
    CHECK(dummy.window->mouse_captured());

    push_key(SDL_SCANCODE_W, true);
    push_mouse(5.0f);
    client::collect_events(devices, *dummy.window);
    CHECK(devices.keys.forward);
    CHECK(devices.mouse.this_frame.x == 5.0f);

    push_focus(false);
    client::collect_events(devices, *dummy.window);
    CHECK_FALSE(dummy.window->mouse_captured());
    CHECK(client::make_input({}, devices.keys, devices.mouse.this_frame, {}).input == sim::Input{});
}

TEST_CASE("a tuning key works once per press") {
    DummyWindow dummy;
    client::DeviceInput devices;
    push_key(SDL_SCANCODE_4, true);
    client::collect_events(devices, *dummy.window);
    REQUIRE(devices.adjustments.size() == 1);
    CHECK(devices.adjustments[0] == client::Adjustment::DragUp);
    client::collect_events(devices, *dummy.window);
    CHECK(devices.adjustments.empty());
}

TEST_CASE("C switches the cell view on, and C again switches it off") {
    DummyWindow dummy;
    client::DeviceInput devices;
    sim::Flight flight;
    client::PlayerSettings settings;
    for (const bool expected : {true, false}) {
        push_key(SDL_SCANCODE_C, true);
        push_key(SDL_SCANCODE_C, false);
        client::collect_events(devices, *dummy.window);
        for (const client::Adjustment adjustment : devices.adjustments) {
            client::adjust(adjustment, flight, settings);
        }
        CHECK(settings.cell_view == expected);
    }
}
