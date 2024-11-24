#version 450 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inTexCoords;
layout (location = 2) in vec3 inNormal;
layout (location = 3) in vec3 inTangent;
layout (location = 4) in vec3 inBitangent;

out vec2 texCoords;
out vec3 normal;
out vec3 tangent;
out vec3 bitangent;

uniform float uvScaling;
uniform vec2 uvOffset;

void main()
{
    gl_Position = vec4(inPos, 1.);
    
    texCoords = (inTexCoords + uvOffset) * uvScaling;
    normal = inNormal;
    tangent = inTangent;
    bitangent = inBitangent;
}