#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;

out vec2 texCoords;
out vec2 warpOffset;

void main()
{
    texCoords = inTexCoords;

    warpOffset = texture(warpmap, inTexCoords).xy - inTexCoords;
    float mixVal = texture(mixTexture, inTexCoords).r;
    warpOffset *= mixVal;

   vec3 warpedPos = inPos;
    warpedPos.xy += warpOffset*2.;
    gl_Position = vec4(warpedPos, 1.0);
    // gl_Position = vec4(inPos, 1.0);
}