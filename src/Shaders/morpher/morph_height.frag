#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D height1;
layout (binding = 3) uniform sampler2D height2;

in vec2 texCoords;

out vec4 fragColor;

void main() {
    vec2 uv = texCoords;
    vec2 uv1 = uv;
    vec2 uv2 = texture(warpmap, uv).xy;

    float mixVal = texture(mixTexture, uv2).r;

    float h1 = texture(height1, uv1).r;
    float h2 = texture(height2, uv2).r;
    float h = mix(h1, h2, mixVal);
    h = clamp(h, 0.0, 1.0);

    fragColor = vec4(h, 0., 0., 1.);
}