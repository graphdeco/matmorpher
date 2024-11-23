#version 450 core

#extension GL_ARB_enhanced_layouts : enable

#define MAX_MATERIALS 4

layout (quads, equal_spacing, ccw) in;


in vec2 patchTexCoords[];
in vec3 patchNormal[];
in vec3 patchTangent[];
in vec3 patchBitangent[];

out vec2 texCoords;
out vec3 worldPos;
out vec3 viewPos;
out vec3 viewNormal;

layout (binding = 3) uniform sampler2D mixmap;
layout (binding = 4) uniform sampler2DArray inverses;
layout (binding = 5) uniform sampler2DArray gcolors;
layout (binding = 6) uniform sampler2DArray invCDFs;
layout (binding = 7) uniform sampler2DArray hmrs;
layout (binding = 8) uniform sampler2DArray normalDetails;

uniform float hfs[MAX_MATERIALS];

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

uniform int showTexture;

uniform bool useLinear;

uniform int numMaterials;

uniform float heightFactorScale;

uniform float renormalizationRadius;

vec2 UVs[MAX_MATERIALS];
float weights[MAX_MATERIALS];


float getComponent(vec4 v, int i){
    switch(i){
        case 0: return v.x;
        case 1: return v.y;
        case 2: return v.z;
        case 3: return v.w;
    }
    return 0.;
}

float getHeight(){
    float h = 0.;
    for(int i = 0; i < numMaterials; ++i){
        h += weights[i] * texture(hmrs, vec3(UVs[i], float(i))).x * hfs[i];
    }
    return clamp(h, 0.0, 1.0);
}

void main(){
    float u = gl_TessCoord.x;
    float v = gl_TessCoord.y;
    float w = gl_TessCoord.z;

    // interpolate texture coordinates
    vec2 t00 = patchTexCoords[0];
    vec2 t01 = patchTexCoords[1];
    vec2 t10 = patchTexCoords[2];
    vec2 t11 = patchTexCoords[3];
    vec2 t0 = (t01 - t00) * u + t00;
    vec2 t1 = (t11 - t10) * u + t10;
    texCoords = (t1 - t0) * v + t0;
    vec2 inverseSize = 1./vec2(textureSize(inverses, 0)); // fix (?) wrong texture borders
    texCoords = texCoords*(1.-inverseSize) + 0.5*inverseSize;

    // compute interpolated vertex position
    vec4 p00 = gl_in[0].gl_Position;
    vec4 p01 = gl_in[1].gl_Position;
    vec4 p10 = gl_in[2].gl_Position;
    vec4 p11 = gl_in[3].gl_Position;
    vec4 p0 = (p01 - p00) * u + p00;
    vec4 p1 = (p11 - p10) * u + p10;
    vec4 position = (p1 - p0) * v + p0;

    // compute interpolated normals
    vec3 n00 = patchNormal[0];
    vec3 n01 = patchNormal[1];
    vec3 n10 = patchNormal[2];
    vec3 n11 = patchNormal[3];
    vec3 n0 = (n01 - n00) * u + n00;
    vec3 n1 = (n11 - n10) * u + n10;
    vec3 normal = (n1 - n0) * v + n0;
    normal = normalize(normal);

    // compute interpolated tangent
    vec3 ta00 = patchTangent[0];
    vec3 ta01 = patchTangent[1];
    vec3 ta10 = patchTangent[2];
    vec3 ta11 = patchTangent[3];
    vec3 ta0 = (ta01 - ta00) * u + ta00;
    vec3 ta1 = (ta11 - ta10) * u + ta10;
    vec3 tangent = (ta1 - ta0) * v + ta0;
    tangent = normalize(tangent);

    // compute interpolated bitangent
    vec3 bi00 = patchBitangent[0];
    vec3 bi01 = patchBitangent[1];
    vec3 bi10 = patchBitangent[2];
    vec3 bi11 = patchBitangent[3];
    vec3 bi0 = (bi01 - bi00) * u + bi00;
    vec3 bi1 = (bi11 - bi10) * u + bi10;
    vec3 bitangent = (bi1 - bi0) * v + bi0;
    bitangent = normalize(bitangent);

    // mat3 modelVec = transpose(inverse(mat3(model)));
    // vec3 T = normalize(modelVec * tangent);
    // vec3 B = normalize(modelVec * bitangent);
    // vec3 N = normalize(modelVec * normal);
    // TBN = mat3(T, B, N);


    vec4 mixVals = texture(mixmap, texCoords);
    for(int i = 0; i < numMaterials; i++){
        weights[i] = getComponent(mixVals, i);
    }
    for(int i = 0; i < numMaterials; i++){
        UVs[i] = texCoords;
    }
    if(!useLinear){
        int layer = 0;
        for(int i = 0; i < numMaterials; i++){
            for(int j = 0; j < numMaterials-1; j++){
                UVs[i] += texture(inverses, vec3(texCoords, float(layer))).xy;
                layer++;
            }
        }
    }

    float h = getHeight();
    if(renormalizationRadius > 0.0) { // for sphere only
        position.xyz = renormalizationRadius * normalize(position.xyz);
    }
    position.xyz = position.xyz + normal * h * 2. * heightFactorScale;
    position.w = 1.;

    vec4 hWorldPos = model * position;
    vec4 hViewPos = view * hWorldPos;

    worldPos = hWorldPos.xyz;
    viewPos = hViewPos.xyz;

    mat3 normalMatrix = transpose(inverse(mat3(view * model)));
    viewNormal = normalMatrix * normal;

    gl_Position = projection * hViewPos;
}