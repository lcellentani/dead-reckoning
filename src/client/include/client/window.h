#pragma once

struct SDL_Window;

namespace dr::client {

// The game's window. Owns SDL itself too, so it must exist before anything else that uses SDL.
class Window {
public:
    // A hidden window still draws, which is all that a scripted run needs.
    explicit Window(bool visible = true);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // While captured, the cursor is hidden and the mouse only reports motion, so turning is not limited by the edge of
    // the screen. The motion is the mouse's own: Windows' pointer acceleration does not touch it.
    void capture_mouse(bool captured);
    [[nodiscard]] bool mouse_captured() const;

    // For the renderer, which draws into it.
    [[nodiscard]] SDL_Window* handle() const { return window_; }

private:
    SDL_Window* window_ = nullptr;
};

}  // namespace dr::client
