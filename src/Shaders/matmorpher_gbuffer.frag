#version 450 core

in vec2 texCoords;
// in mat3 TBN;
in vec3 worldPos;

layout (location = 0) out vec3 outWorldPos;
layout (location = 1) out vec2 outTexCoords;

void main() {
    outWorldPos = worldPos;
    outTexCoords = texCoords;
}