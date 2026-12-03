#pragma once

#include <string>

// These are the settings the engine needs before it opens a window.
struct EngineConfig
{
    std::string title{"Shooter"};
    int width{640};
    int height{480};
    float fixed_timestep{1.0F / 60.0F};
    float max_accumulated_time{0.25F};
    // Set false here to disable VSync; it is enabled by default.
    bool vsync{true};
    // Optional graceful exit used by command-line smoke runs; zero means run until quit.
    float auto_exit_after_seconds{};
};
