#pragma once

#include "engine/Renderer.h"

#include <cstdint>
#include <memory>
#include <vector>

class Actor;

enum class CollisionCategory : std::uint64_t
{
    Player = 1ULL << 0U,
    PlayerMissile = 1ULL << 1U,
    Enemy = 1ULL << 2U,
    EnemyProjectile = 1ULL << 3U
};

using CollisionMask = std::uint64_t;

[[nodiscard]] constexpr CollisionMask operator|(CollisionCategory left, CollisionCategory right) noexcept
{
    return static_cast<CollisionMask>(left) | static_cast<CollisionMask>(right);
}

[[nodiscard]] constexpr CollisionMask operator|(CollisionMask mask, CollisionCategory category) noexcept
{
    return mask | static_cast<CollisionMask>(category);
}

struct CollisionEvent
{
    Actor* first{};
    Actor* second{};
};

// PhysicsWorld hides Box2D handles and owns their lifetime behind the engine API.
class PhysicsWorld
{
public:
    PhysicsWorld();
    ~PhysicsWorld();

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;
    PhysicsWorld(PhysicsWorld&&) = delete;
    PhysicsWorld& operator=(PhysicsWorld&&) = delete;

    void create_box(Actor& actor, Vec2 center_pixels, Vec2 size_pixels,
                    CollisionCategory category, CollisionMask mask,
                    bool sensor, bool bullet = false);
    void destroy_body(Actor& actor) noexcept;
    [[nodiscard]] bool has_body(const Actor& actor) const noexcept;
    void set_velocity(Actor& actor, Vec2 pixels_per_second);
    void set_position(Actor& actor, Vec2 center_pixels, float rotation_radians = 0.0F);
    [[nodiscard]] Vec2 position(const Actor& actor) const;
    [[nodiscard]] std::vector<CollisionEvent> step(float fixed_delta_seconds);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};
