#include <math.h>

static float _erf(float x) {
    // Save the sign of x
    // float sign = 1.f;
    // if (x < 0)
    //     sign = -1.f;
    float sign = (x >= 0.f) ? 1.f : -1.f;
    x = fabsf(x);

    // A&S formula 7.1.26
    float t = 1.0f / (1.0f + 0.3275911f * x);
    float y = 1.0f - (((((1.061405429f * t + -1.453152027f) * t) + 1.421413741f)
        * t + -0.284496736f) * t + 0.254829592f) * t * expf(-x * x);

    return sign * y;
}

static float erf_inv(float x) {
    float w, p;
    w = -logf((1.0f - x) * (1.0f + x));
    if (w < 5.000000f)
    {
        w = w - 2.500000f;
        p = 2.81022636e-08f;
        p = 3.43273939e-07f + p * w;
        p = -3.5233877e-06f + p * w;
        p = -4.39150654e-06f + p * w;
        p = 0.00021858087f + p * w;
        p = -0.00125372503f + p * w;
        p = -0.00417768164f + p * w;
        p = 0.246640727f + p * w;
        p = 1.50140941f + p * w;
    }
    else
    {
        w = sqrtf(w) - 3.000000f;
        p = -0.000200214257f;
        p = 0.000100950558f + p * w;
        p = 0.00134934322f + p * w;
        p = -0.00367342844f + p * w;
        p = 0.00573950773f + p * w;
        p = -0.0076224613f + p * w;
        p = 0.00943887047f + p * w;
        p = 1.00167406f + p * w;
        p = 2.83297682f + p * w;
    }
    return p * x;
}

float CDF(float x, float mu, float sigma) {
    float U = 0.5f * (1 + _erf((x-mu)/(sigma*sqrtf(2.0f))));
    return U;
}

float invCDF(float U, float mu, float sigma) {
    float x = sigma*sqrtf(2.0f) * erf_inv(2.0f*U-1.0f) + mu;
    return x;
}

float CDF_truncated(float x, float mu, float sigma) {
    float U = 0.5f * (1 + _erf((x - mu) / (sigma * sqrtf(2.0f))) / _erf(1 / (2.0f * sigma * sqrtf(2.0f))));
    return U;
}

float invCDF_truncated(float U, float mu, float sigma) {
    float x = sigma * sqrtf(2.0f) * erf_inv((2.0f * U - 1.0f) * _erf(1 / (2.0f * sigma * sqrtf(2.0f)))) + mu;
    return x;
}
