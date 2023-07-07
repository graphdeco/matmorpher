#version 450 core

in vec2 UV;

uniform vec2 resolution;

out vec4 fragColor;

void main()
{
    vec2 fragCoord = gl_FragCoord.xy/resolution;
    fragColor = vec4(UV - fragCoord, 0., 1.);
}