#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 0) uniform sampler2D mixmap;
layout (binding = 1) uniform sampler2D warpmap; // warpmap from A to B

uniform int channel;
uniform bool reverse;

out vec2 UV;

void main()
{
    vec2 UV1 = inTexCoords;
    vec2 UV2 = texture(warpmap, inTexCoords).xy;

    vec2 displacement = (UV2 - UV1) * 2.;

    vec4 mixVals = texture(mixmap, inTexCoords);
    float mixVal = 0.;
    switch(channel){
        case 0: mixVal = mixVals.x; break;
        case 1: mixVal = mixVals.y; break;
        case 2: mixVal = mixVals.z; break;
        case 3: mixVal = mixVals.w; break;
    }

    float t = reverse ? 1. - mixVal : mixVal;
    UV = reverse ? UV2 : UV1;

    vec2 warpedPos = inPos.xy + t*displacement;
    gl_Position = vec4(warpedPos, 0.0, 1.0);
}