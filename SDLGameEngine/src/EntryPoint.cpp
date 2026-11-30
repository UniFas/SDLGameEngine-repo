#include "engine/Engine.h"
#include "engine/Game.h"
#include "engine/Level.h"

#include <exception>
#include <iostream>
#include <memory>

int main()
{
    try
    {
        std::unique_ptr<Game> game = create_game();
        Engine engine{game->config()};
        game->setup(engine);
        engine.run(game->create_first_level());
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Fatal error: " << error.what() << '\n';
    }
    return 1;
}
