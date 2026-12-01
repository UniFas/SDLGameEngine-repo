#include "SdlContext.h"

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdexcept>
#include <string>

namespace
{
class SdlInitGuard
{
public:
    ~SdlInitGuard() { if (active_) SDL_Quit(); }
    void release() noexcept { active_ = false; }
private:
    bool active_{true};
};
}

SdlContext::SdlContext()
{
    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
    {
        throw std::runtime_error(std::string{"SDL initialization failed: "} + SDL_GetError());
    }
    SdlInitGuard init_guard;

    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE))
    {
        throw std::runtime_error{std::string{"OpenGL attribute setup failed: "} + SDL_GetError()};
    }
    init_guard.release();
}

SdlContext::~SdlContext()
{
    SDL_Quit();
}
