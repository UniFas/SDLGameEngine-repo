#version 330 core

in vec2 vTexCoords;

uniform sampler2D uTexture;

out vec4 fragmentColor;

void main()
{
    fragmentColor = texture(uTexture, vTexCoords);
}
