#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 0) uniform sampler2D warpmap; // warpmap from A to B
layout (binding = 1) uniform sampler2D mixmap;

out vec2 UV1;
out vec2 UV2;

void main()
{
    UV1 = inTexCoords;
    UV2 = texture(warpmap, inTexCoords).xy;

    vec2 displacement = (UV2 - UV1) * 2.;
    float mixVal = texture(mixmap, inTexCoords).y; // interpolation from A to B
    vec2 warpedPos = inPos.xy + mixVal*displacement;
    gl_Position = vec4(warpedPos, 0.0, 1.0);
}