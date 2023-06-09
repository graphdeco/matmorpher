#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D roughness1;
layout (binding = 3) uniform sampler2D roughness2;

in vec2 texCoords;
out vec4 fragColor;

void main() {
    vec2 uv = texCoords;
    vec2 uv1 = uv;
    vec2 uv2 = texture(warpmap, uv).xy;

    float mixVal = texture(mixTexture, uv2).r;

    float rSample = texture(roughness1, uv1).r;
    float rSample2 = texture(roughness2, uv2).r;
    rSample = mix(rSample*rSample, rSample2*rSample2, mixVal);
    float roughness = clamp(rSample, 0.04, 1.0);

    fragColor = vec4(roughness, 0., 0., 1.);
}