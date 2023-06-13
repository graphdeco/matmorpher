#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (location = 2) in vec3 inNormal;
layout (location = 3) in vec3 inTangent;
layout (location = 4) in vec3 inBitangent;

layout (binding = 0)  uniform sampler2D displacement;
layout (binding = 1)  uniform sampler2D mixmap;
layout (binding = 6)  uniform sampler2D height1;
layout (binding = 12) uniform sampler2D height2;

out vec2 texCoords;
out mat3 TBN;
out vec3 worldPos;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

uniform float hf1;
uniform float hf2;

uniform int showTexture;

float getHeight(vec2 UV1, vec2 UV2, float t){
    float h1 = texture(height1, UV1).r;
    float h2 = texture(height2, UV2).r;
    float h = mix(h1, h2, t);
    return clamp(h, 0.04, 1.0);
}

void main()
{
    texCoords = inTexCoords;
    if(showTexture >= 0){
        worldPos = inPos;
        gl_Position = vec4(inPos, 1.);
        return;
    }

    mat3 modelVec = transpose(inverse(mat3(model)));
    vec3 T = normalize(modelVec * inTangent);
    vec3 B = normalize(modelVec * inBitangent);
    vec3 N = normalize(modelVec * inNormal);
    TBN = mat3(T, B, N);

    vec4 UVs = texture(displacement, texCoords);
    vec2 UV1 = UVs.xy;
    vec2 UV2 = UVs.zw;
    float mixVal = texture(mixmap, UV1).r;
    float h = getHeight(UV1, UV2, mixVal);
    h *= mix(hf1, hf2, mixVal);
    vec3 pos = inPos + inNormal * h;

    worldPos = (model * vec4(pos, 1.)).xyz;

    gl_Position = projection * view * model * vec4(pos, 1.);
}