#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D metallic1;
layout (binding = 3) uniform sampler2D metallic2;

in vec2 texCoords;

out vec4 fragColor;

void main() {
    vec2 uv = texCoords;
    vec2 uv1 = uv;
    vec2 uv2 = texture(warpmap, uv).xy;

    float mixVal = texture(mixTexture, uv2).r;

    float mSample = texture(metallic1, uv1).r;
    float mSample2 = texture(metallic2, uv2).r;
    mSample = mix(mSample, mSample2, mixVal);
    float metallic = clamp(mSample, 0.0, 1.0);

    fragColor = vec4(metallic, 0., 0., 1.);
}