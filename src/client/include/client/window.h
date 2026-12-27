#pragma once

struct SDL_Window;

namespace dr::client {

// The game's window. Owns SDL itself too, so it must exist before anything else that uses SDL.
class Window {
public:
    Window();
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Hides the cursor and keeps it in the window, so that turning is not limited by the edge of the screen.
    void capture_mouse();

    // For the renderer, which draws into it.
    [[nodiscard]] SDL_Window* handle() const { return window_; }

private:
    SDL_Window* window_ = nullptr;
};

}  // namespace dr::client
