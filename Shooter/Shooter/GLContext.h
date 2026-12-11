#pragma once

#include <SDL3/SDL.h>

// Connects to the GPU when created, disconnects when destroyed.
class GLContext
{
public:
    explicit GLContext(SDL_Window* window);
    ~GLContext();

    GLContext(const GLContext&) = delete;
    GLContext& operator=(const GLContext&) = delete;

private:
    SDL_GLContext context_ = nullptr;
};