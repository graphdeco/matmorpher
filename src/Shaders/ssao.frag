#version 450 core

out float fragColor;
  
in vec2 texCoords;

layout(binding = 0) uniform sampler2D gPosition;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D texNoise;

#define KERNEL_SIZE 64

uniform vec3 samples[KERNEL_SIZE];
uniform vec2 noiseScale;
uniform mat4 projection;
uniform mat4 view;

uniform float radius;
uniform float bias;
uniform float power;

void main()
{
    vec3 fragPos = texture(gPosition, texCoords).xyz;
    vec3 normal = texture(gNormal, texCoords).rgb;
    vec3 randomVec = texture(texNoise, texCoords * noiseScale).xyz;

    vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal));
    vec3 bitangent = cross(normal, tangent);
    mat3 TBN = mat3(tangent, bitangent, normal);

    float occlusion = 0.0;
    for(int i = 0; i < KERNEL_SIZE; i++) {
        // get sample position
        vec4 samplePos = view * vec4(fragPos + (TBN * samples[i]) * radius, 1.);

        vec4 offset = samplePos;
        offset      = projection * offset;    // from view to clip-space
        offset.xyz /= offset.w;               // perspective divide
        offset.xyz  = offset.xyz * 0.5 + 0.5; // transform to range 0.0 - 1.0

        float sampleDepth = texture(gPosition, offset.xy).z;
        float rangeCheck = smoothstep(0.0, 1.0, radius / abs(fragPos.z - sampleDepth));
        occlusion += (sampleDepth >= samplePos.z + bias ? 1.0 : 0.0) * rangeCheck;
    }

    occlusion = 1.0 - (occlusion / float(KERNEL_SIZE));
    fragColor = pow(occlusion, power);
}