#include "engine/Engine.h"
#include "engine/Game.h"
#include "engine/Level.h"

#include <exception>
#include <charconv>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>

#if defined(_DEBUG) && defined(_MSC_VER)
#include <crtdbg.h>
#endif

int main(int argc, char* argv[])
{
#if defined(_DEBUG) && defined(_MSC_VER)
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_LEAK_CHECK_DF);
#endif
    try
    {
        int smoke_seconds{};
        if (argc == 3 && std::string_view{argv[1]} == "--smoke-seconds")
        {
            const std::string_view value{argv[2]};
            const auto [end, error] = std::from_chars(
                value.data(), value.data() + value.size(), smoke_seconds);
            if (error != std::errc{} || end != value.data() + value.size() || smoke_seconds < 1)
                throw std::invalid_argument{"--smoke-seconds requires a positive integer"};
        }
        else if (argc != 1)
        {
            throw std::invalid_argument{"Usage: Shooter [--smoke-seconds N]"};
        }

        std::unique_ptr<Game> game = create_game();
        EngineConfig config = game->config();
        config.auto_exit_after_seconds = static_cast<float>(smoke_seconds);
        Engine engine{config};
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
