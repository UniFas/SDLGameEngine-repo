#include "GLContext.h"

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <stdexcept>
#include <string>

GLContext::GLContext(SDL_Window* window)
{
    context_ = SDL_GL_CreateContext(window);
    if (context_ == nullptr)
    {
        throw std::runtime_error(std::string{"OpenGL context creation failed: "} + SDL_GetError());
    }

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)) == 0)
    {
        SDL_GL_DestroyContext(context_);
        context_ = nullptr;
        throw std::runtime_error{"OpenGL function loading failed"};
    }

    glViewport(0, 0, 640, 480);
}

GLContext::~GLContext()
{
    if (context_ != nullptr)
    {
        SDL_GL_DestroyContext(context_);
    }
}
