#pragma once

#include "engine/Renderer.h"

#include <string>
#include <vector>

// Texture owns one uploaded sprite sheet; magenta transparency is fixed before upload.
class Texture
{
public:
    explicit Texture(const std::string& path);
    Texture(int width, int height, std::vector<unsigned char> pixels, const std::string& name);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&&) = delete;
    Texture& operator=(Texture&&) = delete;

    void bind(unsigned int texture_unit = 0U) const;
    void set_wrap(TextureWrap wrap_mode);
    [[nodiscard]] static std::vector<unsigned char> load_keyed_bmp(const std::string& path,
                                                                   int& width, int& height);
    [[nodiscard]] int width() const noexcept;
    [[nodiscard]] int height() const noexcept;

private:
    unsigned int texture_{};
    int width_{};
    int height_{};
    TextureWrap wrap_mode_{TextureWrap::ClampToEdge};
    void upload(std::vector<unsigned char> pixels, const std::string& name);
};
