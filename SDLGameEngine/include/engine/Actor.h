#pragma once

class InputManager;
class Level;
class PhysicsWorld;
class Renderer;

class PhysicsWorld;

// Actor is one independently updated and drawn piece of a level.
class Actor
{
public:
    virtual ~Actor() = default;
    virtual void on_added(PhysicsWorld&) {}
    virtual void update(float delta_seconds, InputManager& input, Level& level) = 0;
    virtual void after_physics(const PhysicsWorld&) {}
    virtual void on_collision(Actor&, Level&) {}
    virtual void render(Renderer& renderer) const = 0;
};
