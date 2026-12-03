#include "GameActors.h"

#include "Missile.h"
#include "PlayerShip.h"
#include "engine/InputManager.h"
#include "engine/Level.h"
#include "engine/PhysicsWorld.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace
{
// Logical width used to bounce and cull the gameplay actors.
constexpr int kScreenWidth = 640;
// Logical height used to cull the gameplay actors.
constexpr int kScreenHeight = 480;
// Loners reverse direction this far from the horizontal edges.
constexpr float kLonerTurnMargin = 32.0F;
// Distance beyond the lower edge before Rushers are removed.
constexpr float kRusherOffscreenMargin = 32.0F;
// Distance beyond each screen edge before enemy projectiles are removed.
constexpr float kEnemyProjectileOffscreenMargin = 24.0F;
// Horizontal speed of each Loner in pixels per second.
constexpr float kLonerSpeed = 70.0F;
// Time between consecutive Loner shots in seconds.
constexpr float kLonerFireInterval = 2.0F;
// Duration of each Loner animation frame in seconds.
constexpr float kLonerFrameDuration = 0.09F;
// Speed of an enemy projectile in pixels per second.
constexpr float kEnemyProjectileSpeed = 155.0F;
// Enemy projectile spin rate in radians per second.
constexpr float kEnemyProjectileSpin = 5.0F;
// Downward speed of each Rusher in pixels per second.
constexpr float kRusherSpeed = 105.0F;
// Duration of each Rusher animation frame in seconds.
constexpr float kRusherFrameDuration = 0.08F;
// Time between Rusher spawns in seconds.
constexpr float kRusherSpawnInterval = 3.0F;
// Time between Loner spawns in seconds.
constexpr float kLonerSpawnInterval = 5.0F;
// Minimum horizontal distance between a spawn and either screen edge.
constexpr float kSpawnXMargin = 40.0F;
// Vertical position where Rushers enter the screen.
constexpr float kRusherSpawnY = -16.0F;
// Vertical position where Loners enter the screen.
constexpr float kLonerSpawnY = 64.0F;
// Duration of each explosion animation frame in seconds.
constexpr float kExplosionFrameDuration = 0.08F;
// Delay before the player ship respawns in seconds.
constexpr float kRespawnDelay = 2.0F;
// Invulnerability granted when the ship respawns in seconds.
constexpr float kRespawnInvulnerability = 1.25F;
Vec2 aim(Vec2 from, Vec2 to, float speed)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float distance = std::max(1.0F, std::hypot(dx, dy));
    return {dx * speed / distance, dy * speed / distance};
}
}

Enemy::Enemy(Vec2 position, int frame_width, int frame_height, int columns, int rows,
             int frame_count, float frame_duration)
    : position_{position},
      fw_{frame_width},
      fh_{frame_height},
      columns_{columns},
      rows_{rows}
{
    std::vector<int> frames;
    for (int frame = 0; frame < frame_count; ++frame)
    {
        frames.push_back(frame);
    }

    animator_.add_clip("loop", AnimationClip{std::move(frames), frame_duration, true});
    animator_.play("loop");
}

void Enemy::on_added(PhysicsWorld& world)
{
    const Vec2 size{static_cast<float>(fw_), static_cast<float>(fh_)};
    const CollisionMask mask = CollisionCategory::Player | CollisionCategory::PlayerMissile;
    world.create_box(*this, position_, size, CollisionCategory::Enemy, mask, false);
}

void Enemy::update(float delta_seconds, InputManager&, Level&)
{
    static_cast<void>(animator_.update(delta_seconds));
}

void Enemy::after_physics(const PhysicsWorld& world)
{
    if (world.has_body(*this))
    {
        position_ = world.position(*this);
    }
}

void Enemy::on_collision(Actor&, Level&)
{
}

void Enemy::render(Renderer& renderer) const
{
    renderer.draw_sprite(texture(), animator_.frame(), fw_, fh_, columns_, rows_,
                         position_, 0.0F, Vec2{1.0F, 1.0F});
}

Loner::Loner(Vec2 position)
    : Enemy{position, 64, 64, 4, 4, 16, kLonerFrameDuration}
{
}

void Loner::update(float delta_seconds, InputManager& input, Level& level)
{
    Enemy::update(delta_seconds, input, level);

    if (position_.x < kLonerTurnMargin)
    {
        direction_ = 1.0F;
    }
    if (position_.x > static_cast<float>(kScreenWidth) - kLonerTurnMargin)
    {
        direction_ = -1.0F;
    }

    level.physics_world().set_velocity(*this, Vec2{direction_ * kLonerSpeed, 0.0F});
    fire_timer_ += delta_seconds;
    if (fire_timer_ >= kLonerFireInterval)
    {
        fire_timer_ -= kLonerFireInterval;
        if (auto* ship = level.find_actor<PlayerShip>())
        {
            const Vec2 projectile_velocity = aim(position_, ship->position(), kEnemyProjectileSpeed);
            level.spawn(std::make_unique<EnemyProjectile>(position_, projectile_velocity));
        }
    }
}

Rusher::Rusher(Vec2 position)
    : Enemy{position, 64, 32, 4, 6, 24, kRusherFrameDuration}
{
}

void Rusher::update(float delta_seconds, InputManager& input, Level& level)
{
    Enemy::update(delta_seconds, input, level);
    level.physics_world().set_velocity(*this, Vec2{0.0F, kRusherSpeed});

    if (position_.y > static_cast<float>(kScreenHeight) + kRusherOffscreenMargin)
    {
        level.destroy(*this);
    }
}

EnemyProjectile::EnemyProjectile(Vec2 position, Vec2 velocity)
    : position_{position},
      velocity_{velocity},
      angle_{std::atan2(velocity.y, velocity.x)}
{
}

void EnemyProjectile::on_added(PhysicsWorld& world)
{
    const CollisionMask mask = static_cast<CollisionMask>(CollisionCategory::Player);
    world.create_box(*this, position_, Vec2{16.0F, 16.0F},
                     CollisionCategory::EnemyProjectile, mask, true, true);
    world.set_velocity(*this, velocity_);
}

void EnemyProjectile::update(float delta_seconds, InputManager&, Level& level)
{
    angle_ += delta_seconds * kEnemyProjectileSpin;

    const bool outside_left = position_.x < -kEnemyProjectileOffscreenMargin;
    const bool outside_right = position_.x > kScreenWidth + kEnemyProjectileOffscreenMargin;
    const bool above_screen = position_.y < -kEnemyProjectileOffscreenMargin;
    const bool below_screen = position_.y > kScreenHeight + kEnemyProjectileOffscreenMargin;
    if (outside_left || outside_right || above_screen || below_screen)
    {
        level.destroy(*this);
    }
}

void EnemyProjectile::after_physics(const PhysicsWorld& world)
{
    position_ = world.position(*this);
}

void EnemyProjectile::on_collision(Actor& other, Level& level)
{
    if (!hit_ && dynamic_cast<PlayerShip*>(&other) != nullptr)
    {
        hit_ = true;
        level.destroy(*this);
    }
}

void EnemyProjectile::render(Renderer& renderer) const
{
    renderer.draw_sprite("assets/EnWeap6.bmp", 0, 16, 16, 8, 1,
                         position_, angle_, Vec2{1.0F, 1.0F});
}

Explosion::Explosion(Vec2 position)
    : position_{position}
{
    animator_.add_clip(
        "once", AnimationClip{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, kExplosionFrameDuration, false});
    animator_.play("once");
}

void Explosion::update(float delta_seconds, InputManager&, Level& level)
{
    if (animator_.update(delta_seconds))
    {
        level.destroy(*this);
    }
}

void Explosion::render(Renderer& renderer) const
{
    renderer.draw_sprite("assets/explode64.bmp", animator_.frame(), 64, 64, 5, 2,
                         position_, 0.0F, Vec2{1.0F, 1.0F});
}

RespawnTimer::RespawnTimer(int width, int height)
    : width_{width}, height_{height}
{
}

void RespawnTimer::update(float delta_seconds, InputManager&, Level& level)
{
    elapsed_ += delta_seconds;
    if (elapsed_ >= kRespawnDelay)
    {
        level.spawn(std::make_unique<PlayerShip>(width_, height_, kRespawnInvulnerability));
        level.destroy(*this);
    }
}

void RespawnTimer::render(Renderer&) const
{
}

ShooterSpawner::ShooterSpawner(int width)
    : width_{width}
{
}

void ShooterSpawner::update(float delta_seconds, InputManager&, Level& level)
{
    elapsed_ += delta_seconds;
    std::uniform_real_distribution<float> spawn_x{
        kSpawnXMargin, static_cast<float>(width_) - kSpawnXMargin};

    if (elapsed_ >= kRusherSpawnInterval)
    {
        elapsed_ -= kRusherSpawnInterval;
        const Vec2 position{spawn_x(random_), kRusherSpawnY};
        level.spawn(std::make_unique<Rusher>(position));
    }

    loner_elapsed_ += delta_seconds;
    if (loner_elapsed_ >= kLonerSpawnInterval)
    {
        loner_elapsed_ -= kLonerSpawnInterval;
        const Vec2 position{spawn_x(random_), kLonerSpawnY};
        level.spawn(std::make_unique<Loner>(position));
    }
}
