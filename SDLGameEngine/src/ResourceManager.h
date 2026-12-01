#pragma once

#include "Shader.h"
#include "Texture.h"

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

// ResourceManager shares GPU resources by executable-relative path, avoiding duplicate loads.
class ResourceManager
{
public:
    ResourceManager();

    [[nodiscard]] Texture& texture(const std::string& relative_path);
    [[nodiscard]] Texture& star_layer();
    [[nodiscard]] Shader& shader(const std::string& vertex_path, const std::string& fragment_path);

private:
    [[nodiscard]] std::filesystem::path resolve(const std::string& relative_path) const;
    [[nodiscard]] std::unique_ptr<Texture> make_star_layer() const;

    std::filesystem::path base_path_;
    std::unordered_map<std::string, std::unique_ptr<Texture>> textures_;
    std::unordered_map<std::string, std::unique_ptr<Shader>> shaders_;
};
