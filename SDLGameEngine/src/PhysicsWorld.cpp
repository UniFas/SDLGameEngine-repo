#include "engine/PhysicsWorld.h"

#include "engine/Actor.h"
#include <box2d/box2d.h>

#include <unordered_map>

namespace
{
constexpr float kPixelsPerMeter = 100.0F;
b2Vec2 to_meters(Vec2 v) { return {v.x / kPixelsPerMeter, v.y / kPixelsPerMeter}; }
Vec2 to_pixels(b2Vec2 v) { return {v.x * kPixelsPerMeter, v.y * kPixelsPerMeter}; }
}

class PhysicsWorld::Impl
{
public:
    Impl() { const b2WorldDef def = b2DefaultWorldDef(); world = b2CreateWorld(&def); }
    b2WorldId world{};
    std::unordered_map<const Actor*, b2BodyId> bodies;
    ~Impl()
    {
        for (const auto& [actor, body] : bodies) { static_cast<void>(actor); b2DestroyBody(body); }
        if (b2World_IsValid(world)) b2DestroyWorld(world);
    }
};

PhysicsWorld::PhysicsWorld() : impl_{std::make_unique<Impl>()} {}
PhysicsWorld::~PhysicsWorld() = default;

void PhysicsWorld::create_box(Actor& actor, Vec2 center, Vec2 size, CollisionCategory category,
                              CollisionMask mask, bool sensor, bool bullet)
{
    if (has_body(actor)) return;
    b2BodyDef body_def = b2DefaultBodyDef();
    body_def.type = b2_kinematicBody;
    body_def.position = to_meters(center);
    body_def.gravityScale = 0.0F;
    body_def.isBullet = bullet;
    body_def.userData = &actor;
    const b2BodyId body = b2CreateBody(impl_->world, &body_def);
    b2ShapeDef shape_def = b2DefaultShapeDef();
    shape_def.userData = &actor;
    shape_def.isSensor = sensor;
    shape_def.enableSensorEvents = true;
    shape_def.enableContactEvents = false;
    shape_def.filter.categoryBits = static_cast<std::uint64_t>(category);
    shape_def.filter.maskBits = mask;
    const b2Polygon shape = b2MakeBox(size.x / (2.0F * kPixelsPerMeter), size.y / (2.0F * kPixelsPerMeter));
    static_cast<void>(b2CreatePolygonShape(body, &shape_def, &shape));
    impl_->bodies.emplace(&actor, body);
}

void PhysicsWorld::destroy_body(Actor& actor) noexcept
{
    const auto found = impl_->bodies.find(&actor);
    if (found != impl_->bodies.end()) { b2DestroyBody(found->second); impl_->bodies.erase(found); }
}
bool PhysicsWorld::has_body(const Actor& actor) const noexcept { return impl_->bodies.contains(&actor); }
void PhysicsWorld::set_velocity(Actor& actor, Vec2 velocity)
{
    const auto found = impl_->bodies.find(&actor);
    if (found != impl_->bodies.end()) b2Body_SetLinearVelocity(found->second, to_meters(velocity));
}
void PhysicsWorld::set_position(Actor& actor, Vec2 position, float angle)
{
    const auto found = impl_->bodies.find(&actor);
    if (found != impl_->bodies.end()) b2Body_SetTransform(found->second, to_meters(position), b2MakeRot(angle));
}
Vec2 PhysicsWorld::position(const Actor& actor) const
{
    const auto found = impl_->bodies.find(&actor);
    return found == impl_->bodies.end() ? Vec2{} : to_pixels(b2Body_GetPosition(found->second));
}

std::vector<CollisionEvent> PhysicsWorld::step(float delta)
{
    b2World_Step(impl_->world, delta, 4);
    std::vector<CollisionEvent> result;
    const auto append = [&result](b2ShapeId a, b2ShapeId b) {
        auto* first = static_cast<Actor*>(b2Shape_GetUserData(a));
        auto* second = static_cast<Actor*>(b2Shape_GetUserData(b));
        if (first != nullptr && second != nullptr) result.push_back({first, second});
    };
    const b2SensorEvents sensors = b2World_GetSensorEvents(impl_->world);
    for (int i = 0; i < sensors.beginCount; ++i)
        append(sensors.beginEvents[i].sensorShapeId, sensors.beginEvents[i].visitorShapeId);
    return result;
}
