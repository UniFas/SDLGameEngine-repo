#include "Window.h"

#include <SDL3/SDL.h>

#include <stdexcept>
#include <string>

Window::Window(const std::string& title, int width, int height)
{
    window_ = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (window_ == nullptr)
    {
        throw std::runtime_error(std::string{"Window creation failed: "} + SDL_GetError());
    }
}

Window::~Window()
{
    if (window_ != nullptr)
    {
        SDL_DestroyWindow(window_);
    }
}

SDL_Window* Window::native_handle() const noexcept
{
    return window_;
}
