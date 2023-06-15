#version 450 core

layout (vertices=4) out;

in vec2 texCoords[];
in vec3 normal[];
in vec3 tangent[];
in vec3 bitangent[];

out vec2 patchTexCoords[];
out vec3 patchNormal[];
out vec3 patchTangent[];
out vec3 patchBitangent[];

uniform int tessLevel;

void main(){
    gl_out[gl_InvocationID].gl_Position = gl_in[gl_InvocationID].gl_Position;

    patchTexCoords[gl_InvocationID] = texCoords[gl_InvocationID];
    patchNormal[gl_InvocationID] = normal[gl_InvocationID];
    patchTangent[gl_InvocationID] = tangent[gl_InvocationID];
    patchBitangent[gl_InvocationID] = bitangent[gl_InvocationID];

    if(gl_InvocationID == 0){
        gl_TessLevelOuter[0] = tessLevel;
        gl_TessLevelOuter[1] = tessLevel;
        gl_TessLevelOuter[2] = tessLevel;
        gl_TessLevelOuter[3] = tessLevel;

        gl_TessLevelInner[0] = tessLevel;
        gl_TessLevelInner[1] = tessLevel;
    }
}