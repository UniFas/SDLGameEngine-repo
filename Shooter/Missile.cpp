#include "Missile.h"

#include "engine/Level.h"
#include "engine/PhysicsWorld.h"
#include "GameActors.h"

namespace
{
constexpr int kMissileFrameSize = 16;
constexpr int kMissileColumns = 2;
constexpr int kMissileRows = 3;
constexpr float kMissileSpeed = 420.0F;
constexpr float kMissileHalfHeight = 8.0F;
constexpr float kOffscreenMargin = 16.0F;
}

Missile::Missile(Vec2 position)
    : position_{position}
{
}
void Missile::on_added(PhysicsWorld&w){w.create_box(*this,position_,{12,12},CollisionCategory::PlayerMissile,static_cast<CollisionMask>(CollisionCategory::Enemy),true,true);w.set_velocity(*this,{0,-kMissileSpeed});}

void Missile::update(float delta_seconds, InputManager&, Level& level)
{
    static_cast<void>(delta_seconds);
    if (position_.y + kMissileHalfHeight < -kOffscreenMargin)
    {
        level.destroy(*this);
    }
}
void Missile::after_physics(const PhysicsWorld&w){position_=w.position(*this);}
void Missile::on_collision(Actor& other,Level&level){if(dynamic_cast<Enemy*>(&other)){level.spawn(std::make_unique<Explosion>(position_));level.destroy(*this);level.destroy(other);}}

void Missile::render(Renderer& renderer) const
{
    renderer.draw_sprite("assets/missile.bmp", 0, kMissileFrameSize, kMissileFrameSize,
                         kMissileColumns, kMissileRows, position_, 0.0F, Vec2{1.0F, 1.0F});
}
