#pragma once

#include "engine/Actor.h"
#include "engine/Renderer.h"

// Missile moves upward and asks its level to queue removal once it leaves the view.
class Missile final : public Actor
{
public:
    explicit Missile(Vec2 position);
    void on_added(PhysicsWorld&) override;
    void after_physics(const PhysicsWorld&) override;
    void on_collision(Actor&, Level&) override;

    void update(float delta_seconds, InputManager&, Level& level) override;
    void render(Renderer& renderer) const override;

private:
    Vec2 position_;
};
