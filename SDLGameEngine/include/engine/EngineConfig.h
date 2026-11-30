#pragma once

#include <string>

// These are the settings the engine needs before it opens a window.
struct EngineConfig
{
    std::string title{"Shooter"};
    int width{640};
    int height{480};
};
