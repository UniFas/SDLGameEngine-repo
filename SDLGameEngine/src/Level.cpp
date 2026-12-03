#include "engine/Level.h"

#include "engine/Actor.h"
#include "engine/InputManager.h"
#include "engine/Renderer.h"
#include "engine/PhysicsWorld.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

Level::Level() : physics_world_{std::make_unique<PhysicsWorld>()} {}
Level::~Level()
{
    for (const auto& actor : actors_) physics_world_->destroy_body(*actor);
    for (const auto& actor : spawn_queue_) physics_world_->destroy_body(*actor);
}

void Level::spawn(std::unique_ptr<Actor> actor)
{
    if (!actor)
    {
        throw std::invalid_argument{"Cannot spawn a null actor"};
    }
    spawn_queue_.push_back(std::move(actor));
}

void Level::destroy(Actor& actor)
{
    const bool is_owned = std::any_of(actors_.begin(), actors_.end(), [&actor](const auto& owned_actor) {
        return owned_actor.get() == &actor;
    });
    if (!is_owned)
    {
        throw std::invalid_argument{"Cannot destroy an actor that this level does not own"};
    }

    const bool already_queued =
        std::find(destroy_queue_.begin(), destroy_queue_.end(), &actor) != destroy_queue_.end();
    if (!already_queued)
    {
        destroy_queue_.push_back(&actor);
    }
}

void Level::update(float delta_seconds, InputManager& input)
{
    for (const auto& actor : actors_)
    {
        actor->update(delta_seconds, input, *this);
    }
    if (delta_seconds > 0.0F)
    {
        const auto collisions = physics_world_->step(delta_seconds);
        for (const auto& actor : actors_) actor->after_physics(*physics_world_);
        for (const CollisionEvent& event : collisions)
        {
            if (event.first != nullptr && event.second != nullptr &&
                !is_destroy_queued(*event.first) && !is_destroy_queued(*event.second))
            {
                event.first->on_collision(*event.second, *this);
                event.second->on_collision(*event.first, *this);
            }
        }
    }
    apply_queues();
}

void Level::render(Renderer& renderer) const
{
    for (const auto& actor : actors_)
    {
        actor->render(renderer);
    }
}

std::size_t Level::actor_count() const noexcept
{
    return actors_.size();
}

PhysicsWorld& Level::physics_world() noexcept { return *physics_world_; }
bool Level::is_destroy_queued(const Actor& actor) const noexcept
{
    return std::find(destroy_queue_.begin(), destroy_queue_.end(), &actor) != destroy_queue_.end();
}

void Level::apply_queues()
{
    for (Actor* actor_to_destroy : destroy_queue_)
    {
        const auto found = std::find_if(
            actors_.begin(), actors_.end(),
            [actor_to_destroy](const auto& actor)
            {
                return actor.get() == actor_to_destroy;
            });
        if (found != actors_.end())
        {
            physics_world_->destroy_body(**found);
            actors_.erase(found);
        }
    }
    destroy_queue_.clear();

    for (auto& actor : spawn_queue_)
    {
        actor->on_added(*physics_world_);
        actors_.push_back(std::move(actor));
    }
    spawn_queue_.clear();
}
