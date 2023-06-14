#version 450 core

layout (binding = 0) uniform sampler2D previous;

in vec2 texCoords;

out vec4 fragColor;

uniform vec2 mousePos;
uniform float globalVal;
uniform float increment;
uniform float radius;
uniform int material;

void main()
{
    if(globalVal >= 0.) {
        fragColor = vec4(vec3(globalVal), 1.);
        return;
    }

    vec3 prev = texture(previous, texCoords).rgb;

    float s = material == 0 ? -1. : 1.;

    float dst = length(texCoords - mousePos);
    vec3 add = vec3(s * increment) * smoothstep(radius, 0., dst);
    vec3 new = prev + add;
    new = clamp(new, 0., 1.);
    fragColor = vec4(new, 1.);
}