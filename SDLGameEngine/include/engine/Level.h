#pragma once

#include "engine/Actor.h"

#include <cstddef>
#include <memory>
#include <vector>

class InputManager;
class PhysicsWorld;
class Renderer;

// A level is the game content owned by the engine while it runs.
class Level
{
public:
    virtual ~Level();

    Level();
    Level(const Level&) = delete;
    Level& operator=(const Level&) = delete;

    void spawn(std::unique_ptr<Actor> actor);
    void destroy(Actor& actor);
    void update(float delta_seconds, InputManager& input);
    void render(Renderer& renderer) const;
    [[nodiscard]] bool is_destroy_queued(const Actor& actor) const noexcept;
    [[nodiscard]] PhysicsWorld& physics_world() noexcept;
    [[nodiscard]] std::size_t actor_count() const noexcept;

    template <typename T>
    [[nodiscard]] T* find_actor() const
    {
        for (const auto& actor : actors_)
        {
            if (auto* match = dynamic_cast<T*>(actor.get()))
            {
                return match;
            }
        }
        return nullptr;
    }

private:
    void apply_queues();

    std::unique_ptr<PhysicsWorld> physics_world_;
    std::vector<std::unique_ptr<Actor>> actors_;
    std::vector<std::unique_ptr<Actor>> spawn_queue_;
    std::vector<Actor*> destroy_queue_;
};
