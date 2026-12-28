#include "client/window.h"

// We have an ordinary main(), so SDL must not replace it with its own.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdexcept>
#include <string>

namespace dr::client {

Window::Window(bool visible) {
    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error(std::string("SDL_Init: ") + SDL_GetError());
    }
    window_ = SDL_CreateWindow("Dead Reckoning", 1280, 720, SDL_WINDOW_RESIZABLE | (visible ? 0 : SDL_WINDOW_HIDDEN));
    if (window_ == nullptr) {
        throw std::runtime_error(std::string("SDL_CreateWindow: ") + SDL_GetError());
    }
}

Window::~Window() {
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

void Window::capture_mouse(bool captured) {
    SDL_SetWindowRelativeMouseMode(window_, captured);
}

bool Window::mouse_captured() const {
    return SDL_GetWindowRelativeMouseMode(window_);
}

}  // namespace dr::client
