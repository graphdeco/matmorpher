#version 450 core

layout (binding = 0) uniform sampler2D aTexture;

in vec2 texCoords;

out vec4 fragColor;

void main()
{
    fragColor = vec4(texture(aTexture, texCoords).rgb, 1.);
}