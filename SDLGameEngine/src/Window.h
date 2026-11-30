#pragma once

#include <string>

struct SDL_Window;

// Window owns SDL's native window and keeps SDL types out of public headers.
class Window
{
public:
    Window(const std::string& title, int width, int height);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    [[nodiscard]] SDL_Window* native_handle() const noexcept;

private:
    SDL_Window* window_{};
};
