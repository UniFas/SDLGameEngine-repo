#include "ShooterLevel.h"

#include "engine/Engine.h"
#include "engine/Game.h"
#include "engine/InputManager.h"

#include <memory>

namespace
{
constexpr int kWindowWidth = 640;
constexpr int kWindowHeight = 480;

class ShooterGame final : public Game
{
public:
    [[nodiscard]] EngineConfig config() const override
    {
        return EngineConfig{.title = "Xenon 2000 - Stage 4", .width = kWindowWidth, .height = kWindowHeight};
    }

    void setup(Engine& engine) override
    {
        InputManager& input = engine.input();
        input.bind_axis("move_x", {Key::LeftArrow, Key::A}, {Key::RightArrow, Key::D},
                        GamepadAxis::LeftX, GamepadButton::DpadLeft, GamepadButton::DpadRight);
        input.bind_axis("move_y", {Key::UpArrow, Key::W}, {Key::DownArrow, Key::S},
                        GamepadAxis::LeftY, GamepadButton::DpadUp, GamepadButton::DpadDown);
        input.bind_action("fire", {Key::Space}, {GamepadButton::South});
    }

    [[nodiscard]] std::unique_ptr<Level> create_first_level() override
    {
        return std::make_unique<ShooterLevel>(kWindowWidth, kWindowHeight);
    }
};
}

std::unique_ptr<Game> create_game()
{
    return std::make_unique<ShooterGame>();
}
