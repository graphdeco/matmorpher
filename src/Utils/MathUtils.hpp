#pragma once

#include <vector>
#include <algorithm>

template<typename T>
T clamp(T val, T min, T max) {
    return std::min(std::max(val, min), max);
}

int isqrt(int x);

void remap_values_01(
    std::vector<float>& values,
    unsigned int fixed_index,
    float error, int max_iters
);

// from Procedural Stochastic Textures by Tiling and Blending, Deliot et al., sample code
float CDF(float x, float mu, float sigma);
float invCDF(float U, float mu, float sigma);
float CDF_truncated(float x, float mu, float sigma);
float invCDF_truncated(float U, float mu, float sigma);
