#include "GLContext.h"

#include <glad/glad.h>

#include <stdexcept>
#include <string>

GLContext::GLContext(SDL_Window* window)
{
    // Open the phone line to the GPU
    context_ = SDL_GL_CreateContext(window); //context_ is actualy storing the context of created by SDL
    if (context_ == nullptr)
    {
        throw std::runtime_error(std::string("OpenGL context failed: ") + SDL_GetError());
    }

    // Let glad find all the OpenGL functions
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)) == 0)
    {
        SDL_GL_DestroyContext(context_);
        throw std::runtime_error("glad could not load OpenGL");
    }

    // Wait for the screen to refresh before drawing again (vsync)
    SDL_GL_SetSwapInterval(1);
}

GLContext::~GLContext()
{
    if (context_ != nullptr)
    {
        SDL_GL_DestroyContext(context_);
    }
}