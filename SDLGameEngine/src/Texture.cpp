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
    std::vector<unsigned char> pixels = load_keyed_bmp(path, width_, height_);
    upload(std::move(pixels), path);
}

Texture::Texture(int width, int height, std::vector<unsigned char> pixels, const std::string& name)
    : width_{width}, height_{height}
{
    upload(std::move(pixels), name);
}

std::vector<unsigned char> Texture::load_keyed_bmp(const std::string& path, int& width, int& height)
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

    width = rgba->w;
    height = rgba->h;
    if (width <= 0 || height <= 0 || rgba->pitch < width * 4)
    {
        throw std::runtime_error{"BMP has invalid dimensions or row pitch: '" + path + "'"};
    }

    const std::size_t row_size = static_cast<std::size_t>(width) * 4U;
    std::vector<unsigned char> pixels(row_size * static_cast<std::size_t>(height));
    {
        SurfaceLock lock{*rgba};
        const auto* source_pixels = static_cast<const unsigned char*>(rgba->pixels);
        for (int row = 0; row < height; ++row)
        {
            auto* destination_row = pixels.data() + static_cast<std::size_t>(row) * row_size;
            const auto source_row_offset =
                static_cast<std::size_t>(row) * static_cast<std::size_t>(rgba->pitch);
            const auto* source_row = source_pixels + source_row_offset;
            for (int column = 0; column < width; ++column)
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

    return pixels;
}

void Texture::upload(std::vector<unsigned char> pixels, const std::string& name)
{
    if (width_ <= 0 || height_ <= 0 || pixels.size() != static_cast<std::size_t>(width_) *
            static_cast<std::size_t>(height_) * 4U)
    {
        throw std::runtime_error{"Pixel data has invalid dimensions for texture '" + name + "'"};
    }
    for (std::size_t offset = 0; offset < pixels.size(); offset += 4U)
    {
        if (pixels[offset] == 255U && pixels[offset + 1U] == 0U && pixels[offset + 2U] == 255U)
        {
            pixels[offset + 3U] = 0U;
        }
    }

    glGenTextures(1, &texture_);
    if (texture_ == 0U)
    {
        throw std::runtime_error{"OpenGL could not allocate texture for '" + name + "'"};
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

    std::clog << "[debug] Loaded texture: " << name << '\n';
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

void Texture::set_wrap(TextureWrap wrap_mode)
{
    if (wrap_mode_ == wrap_mode) return;
    GLenum gl_wrap = GL_CLAMP_TO_EDGE;
    switch (wrap_mode)
    {
    case TextureWrap::ClampToEdge: gl_wrap = GL_CLAMP_TO_EDGE; break;
    case TextureWrap::Repeat: gl_wrap = GL_REPEAT; break;
    case TextureWrap::MirroredRepeat: gl_wrap = GL_MIRRORED_REPEAT; break;
    }
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(gl_wrap));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(gl_wrap));
    glBindTexture(GL_TEXTURE_2D, 0);
    wrap_mode_ = wrap_mode;
}

int Texture::width() const noexcept
{
    return width_;
}

int Texture::height() const noexcept
{
    return height_;
}
