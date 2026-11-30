#include "ResourceManager.h"

#include <SDL3/SDL.h>

#include <iostream>
#include <stdexcept>
#include <string>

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
