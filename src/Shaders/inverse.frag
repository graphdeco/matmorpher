#version 450 core

in vec2 UV;

out vec4 fragColor;

void main()
{
    fragColor = vec4(UV, 0., 1.);
}