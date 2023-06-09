#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D gcolor;
layout (binding = 3) uniform sampler2D img1_inv_cdf;
layout (binding = 4) uniform sampler2D img2_inv_cdf;

in vec2 texCoords;
out vec4 fragColor;

uniform bool ycbcr;

const int histogram_size = 4096;
const float sigma_gauss = 1.0f / 6.0f;


vec3 rgb2ycbcr(vec3 rgb) {
    return vec3(
        .299f		* rgb.r + .587f		* rgb.g + .114f		* rgb.b,
        -.168736f	* rgb.r - .331264f	* rgb.g + .5f		* rgb.b + 0.5f,
        .5f			* rgb.r - .418688f	* rgb.g - .081312f	* rgb.b + 0.5f
    );
}

vec3 ycbcr2rgb(vec3 ycbcr) {
    ycbcr -= vec3(0.f, 0.5f, 0.5f);
    return vec3(
        ycbcr.x					+ 1.402f	* ycbcr.z,
        ycbcr.x - 0.344136f * ycbcr.y - .714136f	* ycbcr.z,
        ycbcr.x					+ 1.772f	* ycbcr.y
    );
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


void main() {
    float t = texture(mixTexture, texCoords).r;

    if(ycbcr) {
        vec3 gaussCol = texture(gcolor, texCoords).rgb;
        float lut_idx = gaussCol.x;
        vec2 cbcr = gaussCol.yz;
        float yInterp = mix(
            texelFetch(img1_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx, 0.5f, sigma_gauss), 0), 0).r,
            texelFetch(img2_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx, 0.5f, sigma_gauss), 0), 0).r, t);
        vec3 interp = vec3(yInterp, cbcr);
        fragColor = vec4(ycbcr2rgb(interp), 1.);
    } else {
        vec3 lut_idx = texture(gcolor, texCoords).rgb;
        vec3 res = vec3(
            mix(
                texelFetch(img1_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.x, 0.5f, sigma_gauss), 0), 0).r,
                texelFetch(img2_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.x, 0.5f, sigma_gauss), 0), 0).r, t),
            mix(
                texelFetch(img1_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.y, 0.5f, sigma_gauss), 1), 0).r,
                texelFetch(img2_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.y, 0.5f, sigma_gauss), 1), 0).r, t),
            mix(
                texelFetch(img1_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.z, 0.5f, sigma_gauss), 2), 0).r,
                texelFetch(img2_inv_cdf, ivec2((histogram_size - 1) * CDFTruncated(lut_idx.z, 0.5f, sigma_gauss), 2), 0).r, t));

        fragColor = vec4(res, 1.);
    }
}