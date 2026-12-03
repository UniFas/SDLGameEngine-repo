#include "GLRenderer.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
constexpr int kPositionComponents = 2;
constexpr int kTexCoordComponents = 2;
constexpr int kVertexComponents = kPositionComponents + kTexCoordComponents;

void check_gl_error(const char* operation)
{
#if defined(_DEBUG) || !defined(NDEBUG)
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR)
    {
        const std::string message = std::string{"OpenGL error after "} + operation + ": " +
                                    std::to_string(error);
        throw std::runtime_error{message};
    }
#else
    static_cast<void>(operation);
#endif
}
}

GLRenderer::GLRenderer(int logical_width, int logical_height, int drawable_width, int drawable_height)
    : resources_{}, shader_{resources_.shader("shaders/sprite.vert", "shaders/sprite.frag")},
      logical_width_{logical_width}, logical_height_{logical_height}
{
    if (logical_width_ <= 0 || logical_height_ <= 0)
    {
        throw std::invalid_argument{"Logical render dimensions must be positive"};
    }

    constexpr std::array<float, 24> vertices{
        -0.5F, -0.5F, 0.0F, 0.0F,
        -0.5F,  0.5F, 0.0F, 1.0F,
         0.5F,  0.5F, 1.0F, 1.0F,
        -0.5F, -0.5F, 0.0F, 0.0F,
         0.5F,  0.5F, 1.0F, 1.0F,
         0.5F, -0.5F, 1.0F, 0.0F
    };

    glBindVertexArray(vertex_array_.get());
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_.get());
    const auto vertex_data_size = static_cast<GLsizeiptr>(vertices.size() * sizeof(float));
    glBufferData(GL_ARRAY_BUFFER, vertex_data_size, vertices.data(), GL_STATIC_DRAW);

    constexpr GLsizei stride = static_cast<GLsizei>(kVertexComponents * static_cast<int>(sizeof(float)));
    glVertexAttribPointer(0, kPositionComponents, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
    const auto tex_coord_offset = static_cast<std::uintptr_t>(kPositionComponents) * sizeof(float);
    glVertexAttribPointer(1, kTexCoordComponents, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(tex_coord_offset));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader_.use();
    shader_.set_integer("uTexture", 0);
    update_projection();
    resize(drawable_width, drawable_height);
    check_gl_error("renderer setup");

    Texture& first_request = resources_.texture("assets/Ship1.bmp");
    Texture& second_request = resources_.texture("assets/Ship1.bmp");
    if (&first_request != &second_request)
    {
        throw std::runtime_error{"ResourceManager returned different textures for the same path"};
    }
    std::clog << "[debug] ResourceManager cache verified: Ship1.bmp loaded once (two requests).\n";
}

GLRenderer::~GLRenderer() = default;

void GLRenderer::begin_frame(float red, float green, float blue, float alpha)
{
    glClearColor(red, green, blue, alpha);
    glClear(GL_COLOR_BUFFER_BIT);
}

void GLRenderer::resize(int drawable_width, int drawable_height)
{
    if (drawable_width <= 0 || drawable_height <= 0)
    {
        return;
    }

    const float scale = std::min(static_cast<float>(drawable_width) / static_cast<float>(logical_width_),
                                 static_cast<float>(drawable_height) / static_cast<float>(logical_height_));
    const int viewport_width = static_cast<int>(std::lround(static_cast<float>(logical_width_) * scale));
    const int viewport_height = static_cast<int>(std::lround(static_cast<float>(logical_height_) * scale));
    glViewport((drawable_width - viewport_width) / 2, (drawable_height - viewport_height) / 2,
               viewport_width, viewport_height);
    update_projection();
}

void GLRenderer::draw_sprite(const std::string& texture_path, int frame_index,
                             int frame_width, int frame_height, int columns, int rows,
                             Vec2 center, float rotation_radians, Vec2 scale)
{
    if (frame_width <= 0 || frame_height <= 0 || columns <= 0 || rows <= 0 ||
        frame_index < 0 || frame_index >= columns * rows)
    {
        throw std::invalid_argument{"Sprite frame layout or frame index is invalid"};
    }

    Texture& texture = resources_.texture(texture_path);
    if (texture.width() != columns * frame_width || texture.height() != rows * frame_height)
    {
        const std::string message = "Sprite sheet dimensions do not match frame layout for '" +
                                    texture_path + "'";
        throw std::invalid_argument{message};
    }

    const int column = frame_index % columns;
    const int row = frame_index / columns;
    const float half_texel_x = 0.5F / static_cast<float>(texture.width());
    const float half_texel_y = 0.5F / static_cast<float>(texture.height());
    const float texture_width = static_cast<float>(texture.width());
    const float texture_height = static_cast<float>(texture.height());
    const float u_min = static_cast<float>(column * frame_width) / texture_width + half_texel_x;
    const float v_min = static_cast<float>(row * frame_height) / texture_height + half_texel_y;
    const float u_max = static_cast<float>((column + 1) * frame_width) / texture_width - half_texel_x;
    const float v_max = static_cast<float>((row + 1) * frame_height) / texture_height - half_texel_y;

    // The quad is centered at its pivot, so T * R * S scales and rotates around the sprite center.
    glm::mat4 model{1.0F};
    model = glm::translate(model, glm::vec3{center.x, center.y, 0.0F});
    model = glm::rotate(model, rotation_radians, glm::vec3{0.0F, 0.0F, 1.0F});
    model = glm::scale(model, glm::vec3{static_cast<float>(frame_width) * scale.x,
                                        static_cast<float>(frame_height) * scale.y, 1.0F});

    shader_.use();
    shader_.set_matrix("uProjection", projection_);
    shader_.set_matrix("uModel", model);
    shader_.set_vector("uUVRect", glm::vec4{u_min, v_min, u_max, v_max});
    texture.bind();
    glBindVertexArray(vertex_array_.get());
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    check_gl_error("sprite draw");
}

void GLRenderer::draw_scrolling_layer(const std::string& texture_path, float vertical_offset_pixels,
                                      TextureWrap wrap_mode)
{
    if (!std::isfinite(vertical_offset_pixels))
        throw std::invalid_argument{"Background scroll offset must be finite"};

    Texture& texture = texture_path == "@generated/star-layer"
        ? resources_.star_layer()
        : resources_.texture(texture_path);
    if (texture.width() != logical_width_ || texture.height() != logical_height_)
        throw std::invalid_argument{"Scrolling layer dimensions must match the logical resolution for '" +
                                   texture_path + "'"};

    texture.set_wrap(wrap_mode);
    const float offset = -vertical_offset_pixels / static_cast<float>(texture.height());
    glm::mat4 model{1.0F};
    model = glm::translate(model, glm::vec3{static_cast<float>(logical_width_) * 0.5F,
                                            static_cast<float>(logical_height_) * 0.5F, 0.0F});
    model = glm::scale(model, glm::vec3{static_cast<float>(logical_width_),
                                        static_cast<float>(logical_height_), 1.0F});

    shader_.use();
    shader_.set_matrix("uProjection", projection_);
    shader_.set_matrix("uModel", model);
    shader_.set_vector("uUVRect", glm::vec4{0.0F, offset, 1.0F, 1.0F + offset});
    texture.bind();
    glBindVertexArray(vertex_array_.get());
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    check_gl_error("scrolling layer draw");
}

void GLRenderer::update_projection()
{
    projection_ = glm::ortho(0.0F, static_cast<float>(logical_width_),
                             static_cast<float>(logical_height_), 0.0F, -1.0F, 1.0F);
    shader_.use();
    shader_.set_matrix("uProjection", projection_);
}
