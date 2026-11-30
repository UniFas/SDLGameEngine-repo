#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

enum class Key : std::uint8_t
{
    LeftArrow,
    RightArrow,
    UpArrow,
    DownArrow,
    A,
    D,
    W,
    S,
    Space,
    Count
};

enum class GamepadAxis : std::uint8_t
{
    LeftX,
    LeftY
};

enum class GamepadButton : std::uint8_t
{
    South,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight
};

struct InputEvents
{
    bool quit_requested{};
    bool window_resized{};
};

// InputManager maps engine actions and axes to keyboard or standard gamepad controls.
class InputManager
{
public:
    InputManager();
    ~InputManager();

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;
    InputManager(InputManager&&) = delete;
    InputManager& operator=(InputManager&&) = delete;

    void bind_action(std::string name, std::vector<Key> keys, std::vector<GamepadButton> buttons);
    void bind_axis(std::string name, std::vector<Key> negative_keys, std::vector<Key> positive_keys,
                   GamepadAxis stick_axis, GamepadButton negative_button, GamepadButton positive_button);

    [[nodiscard]] InputEvents poll_events();
    void update();
    [[nodiscard]] bool action_pressed(const std::string& name) const;
    [[nodiscard]] float axis_value(const std::string& name) const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};
