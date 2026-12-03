#include "Shader.h"

#include <glad/glad.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
class ShaderHandle
{
public:
    explicit ShaderHandle(GLuint value = 0U) noexcept : value_{value} {}
    ~ShaderHandle() { if (value_ != 0U) glDeleteShader(value_); }
    ShaderHandle(const ShaderHandle&) = delete;
    ShaderHandle& operator=(const ShaderHandle&) = delete;
    ShaderHandle(ShaderHandle&& other) noexcept : value_{other.release()} {}
    [[nodiscard]] GLuint get() const noexcept { return value_; }
    [[nodiscard]] GLuint release() noexcept { const GLuint value = value_; value_ = 0U; return value; }
private:
    GLuint value_{};
};

class ProgramHandle
{
public:
    explicit ProgramHandle(GLuint value = 0U) noexcept : value_{value} {}
    ~ProgramHandle() { if (value_ != 0U) glDeleteProgram(value_); }
    ProgramHandle(const ProgramHandle&) = delete;
    ProgramHandle& operator=(const ProgramHandle&) = delete;
    [[nodiscard]] GLuint get() const noexcept { return value_; }
    [[nodiscard]] GLuint release() noexcept { const GLuint value = value_; value_ = 0U; return value; }
private:
    GLuint value_{};
};

[[nodiscard]] std::string read_file(const std::string& path)
{
    std::ifstream file{path, std::ios::binary};
    if (!file)
    {
        throw std::runtime_error{"Could not open shader file '" + path + "'"};
    }

    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

[[nodiscard]] std::string shader_log(unsigned int shader)
{
    int length{};
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
    {
        return "No shader compiler log was provided.";
    }

    std::string log(static_cast<std::size_t>(length), '\0');
    int written{};
    glGetShaderInfoLog(shader, length, &written, log.data());
    log.resize(static_cast<std::size_t>(written));
    return log;
}

[[nodiscard]] std::string program_log(unsigned int program)
{
    int length{};
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
    {
        return "No program linker log was provided.";
    }

    std::string log(static_cast<std::size_t>(length), '\0');
    int written{};
    glGetProgramInfoLog(program, length, &written, log.data());
    log.resize(static_cast<std::size_t>(written));
    return log;
}

[[nodiscard]] ShaderHandle compile_shader(unsigned int type, const std::string& path)
{
    const std::string source = read_file(path);
    ShaderHandle shader{glCreateShader(type)};
    if (shader.get() == 0U)
    {
        throw std::runtime_error{"Could not create shader for file '" + path + "'"};
    }

    const char* source_data = source.c_str();
    glShaderSource(shader.get(), 1, &source_data, nullptr);
    glCompileShader(shader.get());

    int compiled{};
    glGetShaderiv(shader.get(), GL_COMPILE_STATUS, &compiled);
    if (compiled == 0)
    {
        const std::string message = shader_log(shader.get());
        throw std::runtime_error{"Shader compilation failed for '" + path + "':\n" + message};
    }
    return shader;
}
}

Shader::Shader(const std::string& vertex_path, const std::string& fragment_path)
{
    ShaderHandle vertex = compile_shader(GL_VERTEX_SHADER, vertex_path);
    ShaderHandle fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_path);
    ProgramHandle program{glCreateProgram()};
    if (program.get() == 0U)
    {
        throw std::runtime_error{"Could not create the sprite shader program"};
    }

    glAttachShader(program.get(), vertex.get());
    glAttachShader(program.get(), fragment.get());
    glLinkProgram(program.get());

    int linked{};
    glGetProgramiv(program.get(), GL_LINK_STATUS, &linked);
    if (linked == 0)
    {
        const std::string message = program_log(program.get());
        const std::string error = "Shader link failed for '" + vertex_path + "' and '" +
                                  fragment_path + "':\n" + message;
        throw std::runtime_error{error};
    }
    program_ = program.release();
}

Shader::~Shader()
{
    if (program_ != 0U)
    {
        glDeleteProgram(program_);
    }
}

void Shader::use() const
{
    glUseProgram(program_);
}

void Shader::set_matrix(const std::string& name, const glm::mat4& value)
{
    glUniformMatrix4fv(uniform_location(name), 1, GL_FALSE, &value[0][0]);
}

void Shader::set_vector(const std::string& name, const glm::vec4& value)
{
    glUniform4fv(uniform_location(name), 1, &value[0]);
}

void Shader::set_integer(const std::string& name, int value)
{
    glUniform1i(uniform_location(name), value);
}

int Shader::uniform_location(const std::string& name)
{
    const auto found = uniform_locations_.find(name);
    if (found != uniform_locations_.end())
    {
        return found->second;
    }

    const int location = glGetUniformLocation(program_, name.c_str());
    if (location < 0)
    {
        throw std::runtime_error{"Shader uniform '" + name + "' was not found"};
    }
    uniform_locations_.emplace(name, location);
    return location;
}
