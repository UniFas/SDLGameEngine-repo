#include "engine/InputManager.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_gamepad.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
constexpr float kGamepadDeadZone = 0.18F;

[[nodiscard]] SDL_Scancode to_scancode(Key key)
{
    switch (key)
    {
    case Key::LeftArrow: return SDL_SCANCODE_LEFT;
    case Key::RightArrow: return SDL_SCANCODE_RIGHT;
    case Key::UpArrow: return SDL_SCANCODE_UP;
    case Key::DownArrow: return SDL_SCANCODE_DOWN;
    case Key::A: return SDL_SCANCODE_A;
    case Key::D: return SDL_SCANCODE_D;
    case Key::W: return SDL_SCANCODE_W;
    case Key::S: return SDL_SCANCODE_S;
    case Key::Space: return SDL_SCANCODE_SPACE;
    case Key::Count: break;
    }
    return SDL_SCANCODE_UNKNOWN;
}

[[nodiscard]] SDL_GamepadButton to_sdl_button(GamepadButton button)
{
    switch (button)
    {
    case GamepadButton::South: return SDL_GAMEPAD_BUTTON_SOUTH;
    case GamepadButton::DpadUp: return SDL_GAMEPAD_BUTTON_DPAD_UP;
    case GamepadButton::DpadDown: return SDL_GAMEPAD_BUTTON_DPAD_DOWN;
    case GamepadButton::DpadLeft: return SDL_GAMEPAD_BUTTON_DPAD_LEFT;
    case GamepadButton::DpadRight: return SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
    }
    return SDL_GAMEPAD_BUTTON_INVALID;
}

[[nodiscard]] SDL_GamepadAxis to_sdl_axis(GamepadAxis axis)
{
    switch (axis)
    {
    case GamepadAxis::LeftX: return SDL_GAMEPAD_AXIS_LEFTX;
    case GamepadAxis::LeftY: return SDL_GAMEPAD_AXIS_LEFTY;
    }
    return SDL_GAMEPAD_AXIS_INVALID;
}

struct ActionBinding
{
    std::vector<Key> keys;
    std::vector<GamepadButton> buttons;
};

struct AxisBinding
{
    std::vector<Key> negative_keys;
    std::vector<Key> positive_keys;
    GamepadAxis stick_axis{};
    GamepadButton negative_button{};
    GamepadButton positive_button{};
};

struct GamepadDeleter
{
    void operator()(SDL_Gamepad* gamepad) const noexcept
    {
        if (gamepad != nullptr) SDL_CloseGamepad(gamepad);
    }
};
using GamepadHandle = std::unique_ptr<SDL_Gamepad, GamepadDeleter>;
}

class InputManager::Impl
{
public:
    Impl()
    {
        int gamepad_count{};
        std::unique_ptr<SDL_JoystickID, decltype(&SDL_free)> gamepad_ids{
            SDL_GetGamepads(&gamepad_count), SDL_free};
        if (gamepad_ids != nullptr)
        {
            for (int index = 0; index < gamepad_count; ++index)
            {
                open_gamepad(gamepad_ids.get()[index]);
            }
        }
    }

    ~Impl() = default;

    [[nodiscard]] InputEvents poll_events()
    {
        InputEvents result;
        SDL_Event event{};
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                result.quit_requested = true;
                break;
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                result.window_resized = true;
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
                open_gamepad(event.gdevice.which);
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                close_gamepad(event.gdevice.which);
                break;
            default:
                break;
            }
        }
        return result;
    }

    void update()
    {
        SDL_PumpEvents();
        int key_count{};
        const bool* state = SDL_GetKeyboardState(&key_count);
        const auto count = std::min(key_count, static_cast<int>(keyboard_state_.size()));
        keyboard_state_.fill(false);
        for (int index = 0; index < count; ++index)
        {
            keyboard_state_[static_cast<std::size_t>(index)] = state[index];
        }
    }

    [[nodiscard]] bool action_pressed(const std::string& name) const
    {
        const auto found = actions_.find(name);
        if (found == actions_.end())
        {
            return false;
        }

        for (Key key : found->second.keys)
        {
            if (key_pressed(key))
            {
                return true;
            }
        }
        for (GamepadButton button : found->second.buttons)
        {
            if (button_pressed(button))
            {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] float axis_value(const std::string& name) const
    {
        const auto found = axes_.find(name);
        if (found == axes_.end())
        {
            return 0.0F;
        }

        float value{};
        for (Key key : found->second.negative_keys)
        {
            value -= key_pressed(key) ? 1.0F : 0.0F;
        }
        for (Key key : found->second.positive_keys)
        {
            value += key_pressed(key) ? 1.0F : 0.0F;
        }

        for (const GamepadHandle& gamepad_handle : gamepads_)
        {
            SDL_Gamepad* gamepad = gamepad_handle.get();
            const Sint16 raw_axis = SDL_GetGamepadAxis(gamepad, to_sdl_axis(found->second.stick_axis));
            float stick_value = static_cast<float>(raw_axis) / 32767.0F;
            if (std::abs(stick_value) < kGamepadDeadZone)
            {
                stick_value = 0.0F;
            }
            value += std::clamp(stick_value, -1.0F, 1.0F);
            value += button_pressed(gamepad, found->second.negative_button) ? -1.0F : 0.0F;
            value += button_pressed(gamepad, found->second.positive_button) ? 1.0F : 0.0F;
        }
        return std::clamp(value, -1.0F, 1.0F);
    }

    void bind_action(std::string name, std::vector<Key> keys, std::vector<GamepadButton> buttons)
    {
        actions_.insert_or_assign(std::move(name), ActionBinding{std::move(keys), std::move(buttons)});
    }

    void bind_axis(std::string name, std::vector<Key> negative_keys,
                   std::vector<Key> positive_keys, GamepadAxis stick_axis,
                   GamepadButton negative_button, GamepadButton positive_button)
    {
        AxisBinding binding{
            std::move(negative_keys), std::move(positive_keys),
            stick_axis, negative_button, positive_button};
        axes_.insert_or_assign(std::move(name), std::move(binding));
    }

private:
    [[nodiscard]] bool key_pressed(Key key) const
    {
        const SDL_Scancode scancode = to_scancode(key);
        const auto index = static_cast<std::size_t>(scancode);
        return scancode != SDL_SCANCODE_UNKNOWN && index < keyboard_state_.size() && keyboard_state_[index];
    }

    [[nodiscard]] bool button_pressed(GamepadButton button) const
    {
        return std::any_of(gamepads_.begin(), gamepads_.end(), [button](const GamepadHandle& gamepad) {
            return button_pressed(gamepad.get(), button);
        });
    }

    [[nodiscard]] static bool button_pressed(SDL_Gamepad* gamepad, GamepadButton button)
    {
        return SDL_GetGamepadButton(gamepad, to_sdl_button(button));
    }

    void open_gamepad(SDL_JoystickID instance_id)
    {
        const auto exists = std::any_of(
            gamepads_.begin(), gamepads_.end(),
            [instance_id](const GamepadHandle& gamepad)
            {
                return SDL_GetGamepadID(gamepad.get()) == instance_id;
            });
        if (!exists && SDL_IsGamepad(instance_id))
        {
            if (SDL_Gamepad* gamepad = SDL_OpenGamepad(instance_id))
            {
                gamepads_.emplace_back(gamepad);
            }
        }
    }

    void close_gamepad(SDL_JoystickID instance_id)
    {
        const auto found = std::find_if(
            gamepads_.begin(), gamepads_.end(),
            [instance_id](const GamepadHandle& gamepad)
            {
                return SDL_GetGamepadID(gamepad.get()) == instance_id;
            });
        if (found != gamepads_.end())
        {
            gamepads_.erase(found);
        }
    }

    static constexpr std::size_t kKeyboardStateSize = SDL_SCANCODE_COUNT;
    std::array<bool, kKeyboardStateSize> keyboard_state_{};
    std::vector<GamepadHandle> gamepads_;
    std::unordered_map<std::string, ActionBinding> actions_;
    std::unordered_map<std::string, AxisBinding> axes_;
};

InputManager::InputManager()
    : impl_{std::make_unique<Impl>()}
{
}

InputManager::~InputManager() = default;

void InputManager::bind_action(std::string name, std::vector<Key> keys, std::vector<GamepadButton> buttons)
{
    impl_->bind_action(std::move(name), std::move(keys), std::move(buttons));
}

void InputManager::bind_axis(std::string name, std::vector<Key> negative_keys,
                             std::vector<Key> positive_keys, GamepadAxis stick_axis,
                             GamepadButton negative_button, GamepadButton positive_button)
{
    impl_->bind_axis(std::move(name), std::move(negative_keys), std::move(positive_keys), stick_axis,
                     negative_button, positive_button);
}

InputEvents InputManager::poll_events()
{
    return impl_->poll_events();
}

void InputManager::update()
{
    impl_->update();
}

bool InputManager::action_pressed(const std::string& name) const
{
    return impl_->action_pressed(name);
}

float InputManager::axis_value(const std::string& name) const
{
    return impl_->axis_value(name);
}
