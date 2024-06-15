#pragma once

#include <algorithm>
#include <set>

template<typename T>
T clamp(T x, T min, T max) {
    return std::min(std::max(x, min), max);
}

template<typename T>
T lerp(T a, T b, T f) {
    return a + f * (b - a);
}

template<typename T>
bool is_pow2(T x) {
    return x > 0 && (x & (x - 1)) == 0;
}

int isqrt(int x);