#include "GLHandles.h"

#include <glad/glad.h>

VertexArrayHandle::VertexArrayHandle()
{
    GLuint value{};
    glGenVertexArrays(1, &value);
    value_ = value;
}

VertexArrayHandle::~VertexArrayHandle()
{
    if (value_ != 0U)
    {
        const GLuint value = value_;
        glDeleteVertexArrays(1, &value);
    }
}

BufferHandle::BufferHandle()
{
    GLuint value{};
    glGenBuffers(1, &value);
    value_ = value;
}

BufferHandle::~BufferHandle()
{
    if (value_ != 0U)
    {
        const GLuint value = value_;
        glDeleteBuffers(1, &value);
    }
}
