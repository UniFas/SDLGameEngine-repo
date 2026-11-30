#pragma once

#include <SDL3/SDL_video.h>

// GLContext owns the OpenGL context attached to an existing SDL window.
class GLContext
{
public:
    explicit GLContext(SDL_Window* window);
    ~GLContext();
    GLContext(const GLContext&) = delete;
    GLContext& operator=(const GLContext&) = delete;

private:
    SDL_GLContext context_{};
};
