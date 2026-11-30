#include "engine/Game.h"
#include "engine/Level.h"

#include <memory>

namespace
{
class ShooterLevel final : public Level
{
};

class ShooterGame final : public Game
{
public:
    [[nodiscard]] EngineConfig config() const override
    {
        return EngineConfig{.title = "Xenon 2000 - Stage 1", .width = 640, .height = 480};
    }

    [[nodiscard]] std::unique_ptr<Level> create_first_level() override
    {
        return std::make_unique<ShooterLevel>();
    }
};
}

std::unique_ptr<Game> create_game()
{
    return std::make_unique<ShooterGame>();
}
