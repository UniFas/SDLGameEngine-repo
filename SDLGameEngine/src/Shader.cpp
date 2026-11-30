#include "Shader.h"

#include <glad/glad.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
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

[[nodiscard]] unsigned int compile_shader(unsigned int type, const std::string& path)
{
    const std::string source = read_file(path);
    const unsigned int shader = glCreateShader(type);
    if (shader == 0U)
    {
        throw std::runtime_error{"Could not create shader for file '" + path + "'"};
    }

    const char* source_data = source.c_str();
    glShaderSource(shader, 1, &source_data, nullptr);
    glCompileShader(shader);

    int compiled{};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == 0)
    {
        const std::string message = shader_log(shader);
        glDeleteShader(shader);
        throw std::runtime_error{"Shader compilation failed for '" + path + "':\n" + message};
    }
    return shader;
}
}

Shader::Shader(const std::string& vertex_path, const std::string& fragment_path)
{
    const unsigned int vertex = compile_shader(GL_VERTEX_SHADER, vertex_path);
    unsigned int fragment{};
    try
    {
        fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_path);
    }
    catch (...)
    {
        glDeleteShader(vertex);
        throw;
    }

    program_ = glCreateProgram();
    if (program_ == 0U)
    {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        throw std::runtime_error{"Could not create the sprite shader program"};
    }

    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);

    int linked{};
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (linked == 0)
    {
        const std::string message = program_log(program_);
        glDeleteProgram(program_);
        program_ = 0U;
        throw std::runtime_error{"Shader link failed for '" + vertex_path + "' and '" + fragment_path + "':\n" + message};
    }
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
