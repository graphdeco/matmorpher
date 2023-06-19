#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 1) uniform sampler2D mixmap;
layout (binding = 2) uniform sampler2D warpmap;

out vec2 texCoords;
out vec2 warpOffset;

uniform int showTexture;

void main()
{
    texCoords = inTexCoords;

    if(showTexture == 6){
        warpOffset = texture(warpmap, inTexCoords).xy - inTexCoords;
        float mixVal = texture(mixmap, inTexCoords).y;
        warpOffset *= mixVal;

        vec3 warpedPos = inPos;
        warpedPos.xy += warpOffset*2.;
        gl_Position = vec4(warpedPos, 1.0);
    }
    else {
        warpOffset = vec2(0.);
        gl_Position = vec4(inPos, 1.0);
    }
}