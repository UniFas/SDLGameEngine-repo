#pragma once

#include "engine/EngineConfig.h"

#include <memory>

class Level;

// Engine owns the platform and graphics lifetime, then runs the active level.
class Engine
{
public:
    explicit Engine(const EngineConfig& config);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) = delete;
    Engine& operator=(Engine&&) = delete;

    void run(std::unique_ptr<Level> first_level);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};
