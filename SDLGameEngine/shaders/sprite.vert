#version 330 core

layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoords;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform vec4 uUVRect;

out vec2 vTexCoords;

void main()
{
    gl_Position = uProjection * uModel * vec4(aPosition, 0.0, 1.0);
    vTexCoords = mix(uUVRect.xy, uUVRect.zw, aTexCoords);
}
