#include "engine/Engine.h"

#include "GLContext.h"
#include "GLRenderer.h"
#include "SdlContext.h"
#include "Window.h"
#include "engine/InputManager.h"
#include "engine/Level.h"
#include "engine/Renderer.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <string>

class Engine::Impl
{
public:
    explicit Impl(const EngineConfig& engine_config)
        : config{engine_config}, sdl_context{}, window{config.title, config.width, config.height},
          gl_context{window.native_handle(), config.vsync},
          input{}, renderer{config.width, config.height, config.width, config.height}
    {
        int drawable_width{};
        int drawable_height{};
        if (SDL_GetWindowSizeInPixels(window.native_handle(), &drawable_width, &drawable_height))
        {
            renderer.resize(drawable_width, drawable_height);
        }
    }

    EngineConfig config;
    SdlContext sdl_context;
    Window window;
    GLContext gl_context;
    InputManager input;
    GLRenderer renderer;
};

Engine::Engine(const EngineConfig& config)
    : impl_{}
{
    if (config.width <= 0 || config.height <= 0 || !std::isfinite(config.fixed_timestep) ||
        !std::isfinite(config.max_accumulated_time) || config.fixed_timestep <= 0.0F ||
        config.max_accumulated_time < config.fixed_timestep ||
        !std::isfinite(config.auto_exit_after_seconds) || config.auto_exit_after_seconds < 0.0F)
    {
        throw std::invalid_argument{"Window dimensions and fixed-step timing settings must be valid"};
    }
    impl_ = std::make_unique<Impl>(config);
}

Engine::~Engine() = default;

Renderer& Engine::renderer() noexcept
{
    return impl_->renderer;
}

InputManager& Engine::input() noexcept
{
    return impl_->input;
}

void Engine::run(std::unique_ptr<Level> first_level)
{
    if (first_level == nullptr)
    {
        throw std::invalid_argument{"The first level cannot be null"};
    }

    impl_->input.update();
    first_level->update(0.0F, impl_->input);

    bool running = true;
    float accumulator{};
    auto previous_frame = std::chrono::steady_clock::now();
    const auto run_started = previous_frame;
    while (running)
    {
        if (impl_->config.auto_exit_after_seconds > 0.0F)
        {
            const std::chrono::duration<float> run_time = std::chrono::steady_clock::now() - run_started;
            if (run_time.count() >= impl_->config.auto_exit_after_seconds) break;
        }
        const InputEvents events = impl_->input.poll_events();
        if (events.quit_requested)
        {
            break;
        }
        if (events.window_resized)
        {
            int drawable_width{};
            int drawable_height{};
            if (SDL_GetWindowSizeInPixels(impl_->window.native_handle(), &drawable_width, &drawable_height))
            {
                impl_->renderer.resize(drawable_width, drawable_height);
            }
        }
        impl_->input.update();

        const auto current_frame = std::chrono::steady_clock::now();
        const std::chrono::duration<float> elapsed = current_frame - previous_frame;
        previous_frame = current_frame;
        const float frame_time = std::clamp(elapsed.count(), 0.0F, impl_->config.max_accumulated_time);
        accumulator = std::min(accumulator + frame_time, impl_->config.max_accumulated_time);
        while (accumulator >= impl_->config.fixed_timestep)
        {
            first_level->update(impl_->config.fixed_timestep, impl_->input);
            accumulator -= impl_->config.fixed_timestep;
        }

        impl_->renderer.begin_frame(0.02F, 0.025F, 0.08F, 1.0F);
        first_level->render(impl_->renderer);
        SDL_GL_SwapWindow(impl_->window.native_handle());
    }
}
