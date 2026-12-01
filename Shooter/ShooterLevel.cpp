#include "ShooterLevel.h"

#include "PlayerShip.h"
#include "GameActors.h"
#include "engine/Actor.h"
#include "engine/InputManager.h"
#include "engine/Renderer.h"

#include <cmath>
#include <memory>

namespace
{
constexpr int kLogicalWidth = 640;
constexpr int kLogicalHeight = 480;
// Tune these downward scroll speeds in pixels per second; keep the far field slower.
constexpr float kFarLayerScrollSpeed = 7.0F;
constexpr float kNearLayerScrollSpeed = 29.0F;

class ShooterBackground final : public Actor
{
public:
    void update(float delta_seconds, InputManager&, Level&) override
    {
        far_offset_ = std::fmod(far_offset_ + kFarLayerScrollSpeed * delta_seconds,
                                2.0F * static_cast<float>(kLogicalHeight));
        near_offset_ = std::fmod(near_offset_ + kNearLayerScrollSpeed * delta_seconds,
                                 static_cast<float>(kLogicalHeight));
    }

    void render(Renderer& renderer) const override
    {
        renderer.draw_scrolling_layer("assets/galaxy2.bmp", far_offset_, TextureWrap::MirroredRepeat);
        renderer.draw_scrolling_layer("@generated/star-layer", near_offset_, TextureWrap::Repeat);
    }

private:
    float far_offset_{};
    float near_offset_{};
};
}

ShooterLevel::ShooterLevel(int screen_width, int screen_height)
{
    spawn(std::make_unique<ShooterBackground>());
    spawn(std::make_unique<PlayerShip>(screen_width, screen_height));
    spawn(std::make_unique<ShooterSpawner>(screen_width));
}
