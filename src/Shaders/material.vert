#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 6) uniform sampler2D warpmap;
layout (binding = 7) uniform sampler2D mixMask;

out vec2 texCoords;
out vec2 warpOffset;

uniform int what;

void main()
{
    texCoords = inTexCoords;

    if(what == 6){
        warpOffset = texture(warpmap, inTexCoords).xy - inTexCoords;
        float mixVal = texture(mixMask, inTexCoords).r;
        warpOffset *= mixVal;

        vec3 warpedPos = inPos;
        warpedPos.xy += warpOffset*2.;
        gl_Position = vec4(warpedPos, 1.0);
    } else {
        warpOffset = vec2(0.);
        gl_Position = vec4(inPos, 1.0);
    }
}