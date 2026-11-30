#pragma once

#include <string>

// Texture owns one uploaded sprite sheet; magenta transparency is fixed before upload.
class Texture
{
public:
    explicit Texture(const std::string& path);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&&) = delete;
    Texture& operator=(Texture&&) = delete;

    void bind(unsigned int texture_unit = 0U) const;
    [[nodiscard]] int width() const noexcept;
    [[nodiscard]] int height() const noexcept;

private:
    unsigned int texture_{};
    int width_{};
    int height_{};
};
