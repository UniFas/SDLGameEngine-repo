#pragma once

#include "engine/Actor.h"
#include "engine/Animator.h"
#include "engine/Renderer.h"

// PlayerShip maps input to screen-limited movement, a turning animation and missile fire.
class PlayerShip final : public Actor
{
public:
    PlayerShip(int screen_width, int screen_height);
    PlayerShip(int screen_width, int screen_height, float initial_invulnerability);
    void on_added(PhysicsWorld&) override;
    void after_physics(const PhysicsWorld&) override;
    void on_collision(Actor&, Level&) override;
    [[nodiscard]] Vec2 position() const noexcept { return position_; }

    void update(float delta_seconds, InputManager& input, Level& level) override;
    void render(Renderer& renderer) const override;

private:
    // Starting health restored for the initial and respawned ship.
    static constexpr int kStartingHealth = 3;

    int screen_width_{};
    int screen_height_{};
    Vec2 position_;
    Animator animator_;
    float fire_cooldown_{};
    int health_{kStartingHealth};
    float invulnerability_{};
    bool dying_{};
};
