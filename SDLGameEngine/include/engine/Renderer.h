#pragma once

#include <string>

struct Vec2
{
    float x{};
    float y{};
};

enum class TextureWrap
{
    ClampToEdge,
    Repeat,
    MirroredRepeat
};

// Renderer is the game's drawing API, so game code never needs OpenGL types.
class Renderer
{
public:
    virtual ~Renderer() = default;

    virtual void begin_frame(float red, float green, float blue, float alpha) = 0;
    virtual void resize(int drawable_width, int drawable_height) = 0;
    virtual void draw_sprite(const std::string& texture_path, int frame_index,
                             int frame_width, int frame_height, int columns, int rows,
                             Vec2 center, float rotation_radians, Vec2 scale) = 0;
    virtual void draw_scrolling_layer(const std::string& texture_path, float vertical_offset_pixels,
                                      TextureWrap wrap_mode) = 0;
};
