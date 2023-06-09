#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (location = 2) in vec3 inNormal;
layout (location = 3) in vec3 inTangent;
layout (location = 4) in vec3 inBitangent;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out vec2 texCoords;
out mat3 TBN;
out vec3 worldPos;

void main()
{
    texCoords = inTexCoords;

    mat3 modelVec = transpose(inverse(mat3(model)));
    vec3 T = normalize(modelVec * inTangent);
    vec3 B = normalize(modelVec * inBitangent);
    vec3 N = normalize(modelVec * inNormal);
    TBN = mat3(T, B, N);

    worldPos = (model * vec4(inPos, 1.)).xyz;

    gl_Position = projection * view * model * vec4(inPos, 1.);
}