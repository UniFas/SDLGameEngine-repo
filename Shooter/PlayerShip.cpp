#include "PlayerShip.h"

#include "Missile.h"
#include "engine/InputManager.h"
#include "engine/Level.h"
#include "engine/PhysicsWorld.h"
#include "GameActors.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
constexpr int kShipFrameSize = 64;
constexpr int kShipColumns = 7;
constexpr int kShipRows = 1;
constexpr int kIdleFrame = 3;
constexpr float kShipSpeed = 240.0F;
constexpr float kAnimationFrameDuration = 0.12F;
constexpr float kFireInterval = 0.25F;
constexpr float kMissileHalfSize = 8.0F;
// Invulnerability granted after the ship takes a hit, in seconds.
constexpr float kHitInvulnerabilityDuration = 1.0F;
}

PlayerShip::PlayerShip(int screen_width, int screen_height)
    : screen_width_{screen_width}, screen_height_{screen_height},
      position_{static_cast<float>(screen_width) * 0.5F, static_cast<float>(screen_height) - 48.0F}
{
    animator_.add_clip("idle", AnimationClip{{kIdleFrame}, kAnimationFrameDuration, true});
    animator_.add_clip("left", AnimationClip{{0, 1, 2}, kAnimationFrameDuration, true});
    animator_.add_clip("right", AnimationClip{{4, 5, 6}, kAnimationFrameDuration, true});
    animator_.play("idle");
}
PlayerShip::PlayerShip(int width, int height, float initial_invulnerability)
    : PlayerShip{width, height}
{
    invulnerability_ = initial_invulnerability;
}

void PlayerShip::on_added(PhysicsWorld& world)
{
    const CollisionMask mask = CollisionCategory::Enemy | CollisionCategory::EnemyProjectile;
    world.create_box(*this, position_, Vec2{56.0F, 56.0F}, CollisionCategory::Player, mask, true);
}

void PlayerShip::after_physics(const PhysicsWorld& world)
{
    if (world.has_body(*this))
    {
        position_ = world.position(*this);
    }
}

void PlayerShip::on_collision(Actor& other, Level& level)
{
    if (dying_ || invulnerability_ > 0.0F)
    {
        return;
    }

    const bool enemy_touch = dynamic_cast<Enemy*>(&other) != nullptr;
    const bool projectile_touch = dynamic_cast<EnemyProjectile*>(&other) != nullptr;
    if (!enemy_touch && !projectile_touch)
    {
        return;
    }

    Vec2 contact = position_;
    if (const auto* enemy = dynamic_cast<Enemy*>(&other))
    {
        contact.x = (position_.x + enemy->position().x) * 0.5F;
        contact.y = (position_.y + enemy->position().y) * 0.5F;
    }
    else if (const auto* projectile = dynamic_cast<EnemyProjectile*>(&other))
    {
        contact.x = (position_.x + projectile->position().x) * 0.5F;
        contact.y = (position_.y + projectile->position().y) * 0.5F;
    }

    level.spawn(std::make_unique<Explosion>(contact));
    --health_;
    invulnerability_ = kHitInvulnerabilityDuration;
    if (health_ <= 0)
    {
        dying_ = true;
        level.spawn(std::make_unique<RespawnTimer>(screen_width_, screen_height_));
        level.destroy(*this);
    }
}

void PlayerShip::update(float delta_seconds, InputManager& input, Level& level)
{
    const float move_x = input.axis_value("move_x");
    const float move_y = input.axis_value("move_y");
    invulnerability_ = std::max(0.0F, invulnerability_ - delta_seconds);
    const float magnitude = std::hypot(move_x, move_y);
    const float normalizer = magnitude > 1.0F ? 1.0F / magnitude : 1.0F;
    const Vec2 velocity{move_x * normalizer * kShipSpeed, move_y * normalizer * kShipSpeed};
    level.physics_world().set_velocity(*this, velocity);
    position_.x += velocity.x * delta_seconds;
    position_.y += velocity.y * delta_seconds;

    const float half_ship = static_cast<float>(kShipFrameSize) * 0.5F;
    position_.x = std::clamp(position_.x, half_ship, static_cast<float>(screen_width_) - half_ship);
    position_.y = std::clamp(position_.y, half_ship, static_cast<float>(screen_height_) - half_ship);
    level.physics_world().set_position(*this, position_);

    if (move_x < -0.1F)
    {
        animator_.play("left");
    }
    else if (move_x > 0.1F)
    {
        animator_.play("right");
    }
    else
    {
        animator_.play("idle");
    }
    static_cast<void>(animator_.update(delta_seconds));

    fire_cooldown_ = std::max(0.0F, fire_cooldown_ - delta_seconds);
    if (input.action_pressed("fire") && fire_cooldown_ <= 0.0F)
    {
        const Vec2 missile_position{position_.x, position_.y - half_ship - kMissileHalfSize};
        level.spawn(std::make_unique<Missile>(missile_position));
        fire_cooldown_ = kFireInterval;
    }
}

void PlayerShip::render(Renderer& renderer) const
{
    if (dying_)
    {
        return;
    }
    if (invulnerability_ > 0.0F && static_cast<int>(invulnerability_ * 12.0F) % 2 == 0)
    {
        return;
    }
    renderer.draw_sprite("assets/Ship1.bmp", animator_.frame(), kShipFrameSize, kShipFrameSize,
                         kShipColumns, kShipRows, position_, 0.0F, Vec2{1.0F, 1.0F});
}
