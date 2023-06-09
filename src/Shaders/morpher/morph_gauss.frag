#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D gcolor1;
layout (binding = 3) uniform sampler2D gcolor2;

in vec2 texCoords;
out vec4 fragColor;

uniform bool ycbcr;

const int histogram_size = 4096;
const float sigma_gauss = 1.0f / 6.0f;


float sqr(float x) {
    return x*x;
}

// from https://benedikt-bitterli.me/histogram-tiling/
float soft_clipping(float x, float W) {
    float u = x > 0.5 ? 1.0 - x : x;
    float result;
    if (u >= 0.5 - 0.25*W)
        result = (u - 0.5)/W + 0.5;
    else if (W >= 2.0/3.0)
        result = 8.0*(1.0/W - 1.0)*sqr(u/(2.0 - W)) + (3.0 - 2.0/W)*u/(2.0 - W);
    else if (u >= 0.5 - 0.75*W)
        result = sqr((u - (0.5 - 0.75*W))/W);
    else
        result = 0.0;
    if (x > 0.5)
        result = 1.0 - result;
    return result;
}

float Erf(float x) {
    // Save the sign of x
    int sign = 1;
    if (x < 0)
        sign = -1;
    x = abs(x);

    // A&S formula 7.1.26
    float t = 1.0f / (1.0f + 0.3275911f * x);
    float y = 1.0f - (((((1.061405429f * t + -1.453152027f) * t) + 1.421413741f)
        * t + -0.284496736f) * t + 0.254829592f) * t * exp(-x * x);

    return sign * y;
}

float CDFTruncated(float x, float mu, float sigma) {
    float U = 0.5f * (1 + Erf((x - mu) / (sigma * sqrt(2.0f))) / Erf(1 / (2.0f * sigma * sqrt(2.0f))));
    return U;
}

float interpolation_Burley_Y(float gaussColor_, float gaussColor2_, float mix_val) {
    float t = mix_val;
    float W = sqrt(pow(1.0f - t, 2.0f) + pow(t, 2.0f));

    float G_mix = mix(gaussColor_, gaussColor2_, t);
    G_mix = soft_clipping(G_mix, W);

    float lut_idx = clamp(G_mix, 0.f, 1.f);

    return lut_idx;
}

vec3 interpolation_Burley(vec3 gaussColor_, vec3 gaussColor2_, float mix_val) {
    float t = mix_val;
    float W = sqrt(pow(1.0f - t, 2.0f) + pow(t, 2.0f));

    vec3 G_mix = mix(gaussColor_, gaussColor2_, t);
    G_mix = vec3(
        soft_clipping(G_mix.x, W),
        soft_clipping(G_mix.y, W),
        soft_clipping(G_mix.z, W));

    vec3 lut_idx = clamp(G_mix, 0.f, 1.f);

    return lut_idx;
}

void main() {
    vec2 uv = texCoords;
    vec3 col = vec3(0.);

    // float t = texture(mixTexture, uv).r;
    // vec2 f01 = texture(warpmap, uv).xy - uv;
    // vec2 f10 = -f01;

    // vec3 I0 = texture(gcolor1, uv + t*f10).rgb;
    // vec3 I1 = texture(gcolor2, uv + (1.-t)*f01).rgb;

    // col = (1.-t)*I0 + t*I1;

    vec2 uv1 = uv;
    vec2 uv2 = texture(warpmap, uv).xy;

    float mixVal = texture(mixTexture, uv2).r;

    vec3 gaussColor = texture(gcolor1, uv1).rgb;
    vec3 gaussColor2 = texture(gcolor2, uv2).rgb;
    if (ycbcr) {
        float yInterp = interpolation_Burley_Y(gaussColor.x, gaussColor2.x, mixVal);
        vec2 cbcrInterp = mix(gaussColor.yz, gaussColor2.yz, mixVal);
        vec3 gaussInterp = vec3(yInterp, cbcrInterp);
        col = gaussInterp;
    }
    else {
        col = interpolation_Burley(gaussColor, gaussColor2, mixVal);
    }

    fragColor = vec4(col, 1.);
}