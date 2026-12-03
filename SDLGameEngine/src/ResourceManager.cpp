#include "ResourceManager.h"

#include <SDL3/SDL.h>

#include <iostream>
#include <array>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

ResourceManager::ResourceManager()
{
    const char* executable_path = SDL_GetBasePath();
    if (executable_path == nullptr)
    {
        throw std::runtime_error{std::string{"Could not get executable path: "} + SDL_GetError()};
    }

    base_path_ = executable_path;
}

Texture& ResourceManager::texture(const std::string& relative_path)
{
    const std::string path = resolve(relative_path).string();
    const auto found = textures_.find(path);
    if (found != textures_.end())
    {
        return *found->second;
    }

    auto loaded = std::make_unique<Texture>(path);
    Texture& texture_reference = *loaded;
    textures_.emplace(path, std::move(loaded));
    return texture_reference;
}

Texture& ResourceManager::star_layer()
{
    constexpr const char* key = "@generated/star-layer";
    const auto found = textures_.find(key);
    if (found != textures_.end()) return *found->second;
    auto generated = make_star_layer();
    Texture& result = *generated;
    textures_.emplace(key, std::move(generated));
    return result;
}

std::unique_ptr<Texture> ResourceManager::make_star_layer() const
{
    constexpr int tile_width = 640;
    constexpr int tile_height = 480;
    constexpr int sprite_width = 4;
    constexpr int sprite_height = 4;
    constexpr int sheet_columns = 8;
    constexpr int sheet_rows = 2;
    constexpr int star_count = 260;
    constexpr unsigned int random_seed = 0x5EEDU;
    const std::array<std::string, 3> paths{
        resolve("assets/GDust.bmp").string(),
        resolve("assets/MDust.bmp").string(),
        resolve("assets/SDust.bmp").string()
    };
    std::array<std::vector<unsigned char>, 3> sheets;
    for (std::size_t i = 0; i < paths.size(); ++i)
    {
        int width{};
        int height{};
        sheets[i] = Texture::load_keyed_bmp(paths[i], width, height);
        if (width != sheet_columns * sprite_width || height != sheet_rows * sprite_height)
            throw std::runtime_error{"Dust sprite sheet dimensions changed: '" + paths[i] + "'"};
    }

    std::vector<unsigned char> pixels(static_cast<std::size_t>(tile_width) * tile_height * 4U, 0U);
    std::mt19937 random{random_seed};
    std::uniform_int_distribution<int> sheet_choice{0, static_cast<int>(sheets.size()) - 1};
    std::uniform_int_distribution<int> frame_choice{0, sheet_columns * sheet_rows - 1};
    std::uniform_int_distribution<int> position_x{0, tile_width - 1};
    std::uniform_int_distribution<int> position_y{0, tile_height - 1};
    std::uniform_int_distribution<int> scale_choice{1, 3};

    for (int star = 0; star < star_count; ++star)
    {
        const int sheet_index = sheet_choice(random);
        const int frame = frame_choice(random);
        const int source_x = (frame % sheet_columns) * sprite_width;
        const int source_y = (frame / sheet_columns) * sprite_height;
        const int scale = scale_choice(random);
        const int destination_x = position_x(random);
        const int destination_y = position_y(random);
        const auto& sheet = sheets[static_cast<std::size_t>(sheet_index)];
        for (int y = 0; y < sprite_height; ++y)
        {
            for (int x = 0; x < sprite_width; ++x)
            {
                const std::size_t source_pixel =
                    static_cast<std::size_t>(source_y + y) * sheet_columns * sprite_width +
                    static_cast<std::size_t>(source_x + x);
                const std::size_t source_offset = source_pixel * 4U;
                if (sheet[source_offset + 3U] == 0U) continue;
                for (int sy = 0; sy < scale; ++sy)
                {
                    for (int sx = 0; sx < scale; ++sx)
                    {
                        const int dx = (destination_x + x * scale + sx) % tile_width;
                        const int dy = (destination_y + y * scale + sy) % tile_height;
                        const std::size_t destination_offset =
                            (static_cast<std::size_t>(dy) * tile_width + dx) * 4U;
                        for (std::size_t channel = 0; channel < 4U; ++channel)
                            pixels[destination_offset + channel] = sheet[source_offset + channel];
                    }
                }
            }
        }
    }

    return std::make_unique<Texture>(tile_width, tile_height, std::move(pixels), "generated star layer");
}

Shader& ResourceManager::shader(const std::string& vertex_path, const std::string& fragment_path)
{
    const std::string vertex = resolve(vertex_path).string();
    const std::string fragment = resolve(fragment_path).string();
    const std::string key = vertex + "\n" + fragment;
    const auto found = shaders_.find(key);
    if (found != shaders_.end())
    {
        return *found->second;
    }

    auto loaded = std::make_unique<Shader>(vertex, fragment);
    Shader& shader_reference = *loaded;
    shaders_.emplace(key, std::move(loaded));
    return shader_reference;
}

std::filesystem::path ResourceManager::resolve(const std::string& relative_path) const
{
    const std::filesystem::path path{relative_path};
    if (path.is_absolute())
    {
        return path.lexically_normal();
    }
    return (base_path_ / path).lexically_normal();
}
