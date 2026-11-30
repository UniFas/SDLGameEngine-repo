#pragma once

#include "engine/EngineConfig.h"

#include <memory>

class Engine;
class Level;

// A game supplies its settings and first level; the engine owns main().
class Game
{
public:
    virtual ~Game() = default;
    [[nodiscard]] virtual EngineConfig config() const { return {}; }
    virtual void setup(Engine&) {}
    [[nodiscard]] virtual std::unique_ptr<Level> create_first_level() = 0;
};

[[nodiscard]] std::unique_ptr<Game> create_game();
