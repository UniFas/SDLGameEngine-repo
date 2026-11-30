#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include <string>
#include <unordered_map>

// Shader owns one linked GLSL program and caches its uniform slots after lookup.
class Shader
{
public:
    Shader(const std::string& vertex_path, const std::string& fragment_path);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&&) = delete;
    Shader& operator=(Shader&&) = delete;

    void use() const;
    void set_matrix(const std::string& name, const glm::mat4& value);
    void set_vector(const std::string& name, const glm::vec4& value);
    void set_integer(const std::string& name, int value);

private:
    [[nodiscard]] int uniform_location(const std::string& name);

    unsigned int program_{};
    std::unordered_map<std::string, int> uniform_locations_;
};
