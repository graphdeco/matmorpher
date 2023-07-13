#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 0) uniform sampler2D mixmap;

out vec2 texCoords;
uniform int showTexture;

void main()
{
    texCoords = inTexCoords;
    gl_Position = vec4(inPos, 1.0);
}