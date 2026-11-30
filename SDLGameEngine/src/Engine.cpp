#include "engine/Engine.h"

#include "GLContext.h"
#include "SdlContext.h"
#include "Window.h"
#include "engine/Level.h"

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <stdexcept>
#include <string>

class Engine::Impl
{
public:
    explicit Impl(const EngineConfig& engine_config)
        : sdl_context{}, window{engine_config.title, engine_config.width, engine_config.height},
          gl_context{window.native_handle()}
    {
    }

    SdlContext sdl_context;
    Window window;
    GLContext gl_context;
};

Engine::Engine(const EngineConfig& config)
    : impl_{}
{
    if (config.width <= 0 || config.height <= 0)
    {
        throw std::invalid_argument{"Window dimensions must be positive"};
    }
    impl_ = std::make_unique<Impl>(config);
}

Engine::~Engine() = default;

void Engine::run(std::unique_ptr<Level> first_level)
{
    if (first_level == nullptr)
    {
        throw std::invalid_argument{"The first level cannot be null"};
    }

    bool running = true;
    while (running)
    {
        SDL_Event event{};
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
        }

        glClearColor(0.02F, 0.025F, 0.08F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        SDL_GL_SwapWindow(impl_->window.native_handle());
    }
}
