#pragma once

#include "engine/Level.h"

// ShooterLevel starts with the player ship; actors add their own missiles through its queues.
class ShooterLevel final : public Level
{
public:
    ShooterLevel(int screen_width, int screen_height);
};
