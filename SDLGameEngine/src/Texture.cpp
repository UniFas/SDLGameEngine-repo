#include "Texture.h"

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using SurfacePointer = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

class SurfaceLock
{
public:
    explicit SurfaceLock(SDL_Surface& surface)
        : surface_{surface}, locked_{SDL_MUSTLOCK(&surface) != 0}
    {
        if (locked_ && !SDL_LockSurface(&surface_))
        {
            throw std::runtime_error(std::string{"Could not lock BMP pixels: "} + SDL_GetError());
        }
    }

    ~SurfaceLock()
    {
        if (locked_)
        {
            SDL_UnlockSurface(&surface_);
        }
    }

private:
    SDL_Surface& surface_;
    bool locked_;
};
}

Texture::Texture(const std::string& path)
{
    SurfacePointer source{SDL_LoadBMP(path.c_str()), SDL_DestroySurface};
    if (!source)
    {
        throw std::runtime_error{"Could not load BMP '" + path + "': " + SDL_GetError()};
    }

    SurfacePointer rgba{SDL_ConvertSurface(source.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
    if (!rgba)
    {
        throw std::runtime_error{"Could not convert BMP '" + path + "' to RGBA32: " + SDL_GetError()};
    }

    width_ = rgba->w;
    height_ = rgba->h;
    if (width_ <= 0 || height_ <= 0 || rgba->pitch < width_ * 4)
    {
        throw std::runtime_error{"BMP has invalid dimensions or row pitch: '" + path + "'"};
    }

    const std::size_t row_size = static_cast<std::size_t>(width_) * 4U;
    std::vector<unsigned char> pixels(row_size * static_cast<std::size_t>(height_));
    {
        SurfaceLock lock{*rgba};
        const auto* source_pixels = static_cast<const unsigned char*>(rgba->pixels);
        for (int row = 0; row < height_; ++row)
        {
            auto* destination_row = pixels.data() + static_cast<std::size_t>(row) * row_size;
            const auto* source_row = source_pixels + static_cast<std::size_t>(row) * static_cast<std::size_t>(rgba->pitch);
            for (int column = 0; column < width_; ++column)
            {
                const std::size_t offset = static_cast<std::size_t>(column) * 4U;
                destination_row[offset] = source_row[offset];
                destination_row[offset + 1U] = source_row[offset + 1U];
                destination_row[offset + 2U] = source_row[offset + 2U];
                destination_row[offset + 3U] = (source_row[offset] == 255U && source_row[offset + 1U] == 0U &&
                                                 source_row[offset + 2U] == 255U)
                    ? 0U
                    : source_row[offset + 3U];
            }
        }
    }

    glGenTextures(1, &texture_);
    if (texture_ == 0U)
    {
        throw std::runtime_error{"OpenGL could not allocate texture for '" + path + "'"};
    }

    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    int previous_alignment{4};
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width_, height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_alignment);
    glBindTexture(GL_TEXTURE_2D, 0);

    std::clog << "[debug] Loaded texture: " << path << '\n';
}

Texture::~Texture()
{
    if (texture_ != 0U)
    {
        glDeleteTextures(1, &texture_);
    }
}

void Texture::bind(unsigned int texture_unit) const
{
    glActiveTexture(GL_TEXTURE0 + texture_unit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}

int Texture::width() const noexcept
{
    return width_;
}

int Texture::height() const noexcept
{
    return height_;
}
