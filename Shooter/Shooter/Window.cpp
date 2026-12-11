#include "Window.h"

#include <stdexcept>

Window::Window(const std::string& title, int width, int height) 
{
    window_ = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_OPENGL); // check in to the hotel
    if (window_ == nullptr)
    {
        throw std::runtime_error(std::string("Window failed: ") + SDL_GetError()); // No key was given, so check in failed
    }
}

Window::~Window()
{
    if (window_ != nullptr)
    {
        SDL_DestroyWindow(window_); // check out from hotel
    }
}

SDL_Window* Window::handle() const
{
    return window_;
}