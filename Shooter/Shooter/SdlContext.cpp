#include "SdlContext.h"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

SdlContext::SdlContext()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        throw std::runtime_error(std::string("SDL failed to start: ") + SDL_GetError());
    }

    // Ask for OpenGL version 3.3, "core" profile
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
}

SdlContext::~SdlContext()
{
    SDL_Quit();
}