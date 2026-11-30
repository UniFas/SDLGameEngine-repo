#include "ShooterLevel.h"

#include "PlayerShip.h"
#include "GameActors.h"

#include <memory>

ShooterLevel::ShooterLevel(int screen_width, int screen_height)
{
    spawn(std::make_unique<PlayerShip>(screen_width, screen_height));
    spawn(std::make_unique<ShooterSpawner>(screen_width));
}
