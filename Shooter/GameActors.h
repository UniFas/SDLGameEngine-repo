#pragma once
#include "engine/Actor.h"
#include "engine/Animator.h"
#include "engine/Renderer.h"
#include <random>

class PlayerShip;
class Enemy : public Actor
{
public:
    Enemy(Vec2 position, int fw, int fh, int columns, int rows, int frames, float frame_time);
    void on_added(PhysicsWorld&) override;
    void update(float, InputManager&, Level&) override;
    void after_physics(const PhysicsWorld&) override;
    void on_collision(Actor&, Level&) override;
    void render(Renderer&) const override;
    [[nodiscard]] virtual const char* texture() const = 0;
    [[nodiscard]] Vec2 position() const noexcept { return position_; }
protected:
    Vec2 position_;
    int fw_, fh_, columns_, rows_;
    Animator animator_;
};
class Loner final : public Enemy
{
public:
    explicit Loner(Vec2 position);
    const char* texture() const override { return "assets/LonerA.bmp"; }
    void update(float, InputManager&, Level&) override;
private:
    float fire_timer_{};
    float direction_{1.0F};
};
class Rusher final : public Enemy
{
public:
    explicit Rusher(Vec2 position);
    const char* texture() const override { return "assets/rusher.bmp"; }
    void update(float, InputManager&, Level&) override;
};
class EnemyProjectile final : public Actor
{
public:
    EnemyProjectile(Vec2 position, Vec2 velocity);
    [[nodiscard]] Vec2 position() const noexcept { return position_; }
    void on_added(PhysicsWorld&) override;
    void update(float, InputManager&, Level&) override;
    void after_physics(const PhysicsWorld&) override;
    void on_collision(Actor&, Level&) override;
    void render(Renderer&) const override;
private:
    Vec2 position_;
    Vec2 velocity_;
    float angle_{};
    bool hit_{};
};
class Explosion final : public Actor
{
public:
    explicit Explosion(Vec2 position);
    void update(float, InputManager&, Level&) override;
    void render(Renderer&) const override;
private:
    Vec2 position_;
    Animator animator_;
};
class RespawnTimer final : public Actor
{
public:
    RespawnTimer(int width, int height);
    void update(float, InputManager&, Level&) override;
    void render(Renderer&) const override;
private:
    int width_{};
    int height_{};
    float elapsed_{};
};
class ShooterSpawner final : public Actor
{
public:
    explicit ShooterSpawner(int width);
    void update(float, InputManager&, Level&) override;
    void render(Renderer&) const override {}
private:
    int width_{};
    float elapsed_{};
    float loner_elapsed_{};
    std::mt19937 random_{std::random_device{}()};
};
