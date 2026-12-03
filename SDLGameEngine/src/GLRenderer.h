#pragma once

#include "ResourceManager.h"
#include "GLHandles.h"
#include "engine/Renderer.h"

#include <glm/mat4x4.hpp>

#include <cstdint>

// GLRenderer draws every sprite with one shared textured quad and a per-sprite transform.
class GLRenderer final : public Renderer
{
public:
    GLRenderer(int logical_width, int logical_height, int drawable_width, int drawable_height);
    ~GLRenderer() override;

    GLRenderer(const GLRenderer&) = delete;
    GLRenderer& operator=(const GLRenderer&) = delete;

    void begin_frame(float red, float green, float blue, float alpha) override;
    void resize(int drawable_width, int drawable_height) override;
    void draw_sprite(const std::string& texture_path, int frame_index,
                     int frame_width, int frame_height, int columns, int rows,
                     Vec2 center, float rotation_radians, Vec2 scale) override;
    void draw_scrolling_layer(const std::string& texture_path, float vertical_offset_pixels,
                              TextureWrap wrap_mode) override;

private:
    void update_projection();

    ResourceManager resources_;
    Shader& shader_;
    VertexArrayHandle vertex_array_;
    BufferHandle vertex_buffer_;
    int logical_width_{};
    int logical_height_{};
    glm::mat4 projection_{1.0F};
};
