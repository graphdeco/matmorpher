#version 450 core

in vec2 UV1;
in vec2 UV2;

out vec4 fragColor;

void main()
{
    fragColor = vec4(UV1, UV2);
}