#pragma once

#include <SDL3/SDL.h>
#include <string>

// the job is to create a window and to destroy it
class Window
{
public:
    Window(const std::string& title, int width, int height);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    SDL_Window* handle() const;

private:
    SDL_Window* window_ = nullptr;
};
