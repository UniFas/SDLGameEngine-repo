#pragma once

#include <cstdint>

// Small, non-copyable owners for the OpenGL objects held by GLRenderer.
class VertexArrayHandle
{
public:
    VertexArrayHandle();
    ~VertexArrayHandle();
    VertexArrayHandle(const VertexArrayHandle&) = delete;
    VertexArrayHandle& operator=(const VertexArrayHandle&) = delete;

    [[nodiscard]] std::uint32_t get() const noexcept { return value_; }

private:
    std::uint32_t value_{};
};

class BufferHandle
{
public:
    BufferHandle();
    ~BufferHandle();
    BufferHandle(const BufferHandle&) = delete;
    BufferHandle& operator=(const BufferHandle&) = delete;

    [[nodiscard]] std::uint32_t get() const noexcept { return value_; }

private:
    std::uint32_t value_{};
};
