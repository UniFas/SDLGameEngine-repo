#include "GLContext.h"

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <stdexcept>
#include <string>

namespace
{
class ContextHandle
{
public:
    explicit ContextHandle(SDL_GLContext value) noexcept : value_{value} {}
    ~ContextHandle() { if (value_ != nullptr) SDL_GL_DestroyContext(value_); }
    ContextHandle(const ContextHandle&) = delete;
    ContextHandle& operator=(const ContextHandle&) = delete;
    [[nodiscard]] SDL_GLContext get() const noexcept { return value_; }
    [[nodiscard]] SDL_GLContext release() noexcept
    {
        const SDL_GLContext value = value_;
        value_ = nullptr;
        return value;
    }
private:
    SDL_GLContext value_{};
};
}

GLContext::GLContext(SDL_Window* window, bool vsync)
{
    ContextHandle context{SDL_GL_CreateContext(window)};
    if (context.get() == nullptr)
    {
        throw std::runtime_error(std::string{"OpenGL context creation failed: "} + SDL_GetError());
    }

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)) == 0)
    {
        throw std::runtime_error{"OpenGL function loading failed"};
    }

    const int swap_interval = vsync ? 1 : 0;
    if (!SDL_GL_SetSwapInterval(swap_interval))
    {
        SDL_LogWarn(SDL_LOG_CATEGORY_VIDEO, "Could not set the OpenGL swap interval: %s", SDL_GetError());
    }

    context_ = context.release();
}

GLContext::~GLContext()
{
    if (context_ != nullptr)
    {
        SDL_GL_DestroyContext(context_);
    }
}
