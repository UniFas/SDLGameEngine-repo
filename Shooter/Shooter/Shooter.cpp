#include "SdlContext.h"
#include "Window.h"
#include "GLContext.h"

#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>



// Vertex shader: runs once for each corner. It decides WHERE the corner is.
const char* vertex_source = R"(
#version 330 core
layout (location = 0) in vec2 aPosition;
void main()
{
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
)";

// Fragment shader: runs once for each pixel inside the shape. It decides the COLOR.
const char* fragment_source = R"(
#version 330 core
out vec4 FragColor;
void main()
{
    FragColor = vec4(0.0, 0.0, 1.0, 1.0);
}
)";

// Compiles shader and reports erros
GLuint compile_shader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);    //  make an empty shader
    glShaderSource(shader, 1, &source, nullptr);     // give the texture
    glCompileShader(shader);                 // translates to GPU

    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == 0)
    {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        throw std::runtime_error(std::string("Shader compile error: ") + log);
    }
    return shader;
}

int main()
{
    try
    {
        SdlContext sdl;
        Window window("Xenon Clone", 640, 480);
        GLContext gl(window.handle());

        // Build the shader program 
        GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_source);
        GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_source);

        GLuint program = glCreateProgram();
        glAttachShader(program, vertex_shader);
        glAttachShader(program, fragment_shader);
        glLinkProgram(program);

        int linked = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked == 0)
        {
            char log[512];
            glGetProgramInfoLog(program, 512, nullptr, log);
            throw std::runtime_error(std::string("Shader link error: ") + log);
        }
        glDeleteShader(vertex_shader);   
        glDeleteShader(fragment_shader);

        //  The triangle
        float vertices[] = {
            -0.5F, -0.5F,   // bottom left
             0.5F, -0.5F,   // bottom right
             0.0F,  0.5F    // top middle
        };

        GLuint vao = 0;
        GLuint vbo = 0;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);

        //  The game loop 
        bool running = true;
        while (running)
        {
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT)
                {
                    running = false;
                }
            }

            glClearColor(0.02F, 0.025F, 0.08F, 1.0F);
            glClear(GL_COLOR_BUFFER_BIT);

            glUseProgram(program);         
            glBindVertexArray(vao);       
            glDrawArrays(GL_TRIANGLES, 0, 3);   

            SDL_GL_SwapWindow(window.handle());
        }

    
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteProgram(program);
    }
    catch (const std::exception& error)
    {
        std::cout << "Fatal error: " << error.what() << "\n";
        return 1;
    }

    return 0;
}