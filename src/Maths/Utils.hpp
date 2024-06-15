#pragma once

#include <algorithm>
#include <set>

/// Clamps a value between the given min and max.
template<typename T>
T clamp(T x, T min, T max) {
    return std::min(std::max(x, min), max);
}

/// Linearly interpolation between a and b by t. 
template<typename T>
T lerp(T a, T b, T f) {
    return a + f * (b - a);
}

/// Returns true if the provided *integer* is a
/// power of two. 
template<typename T>
bool is_pow2(T x) {
    return x > 0 && (x & (x - 1)) == 0;
}

/// Computes the integer square root of a number.
int isqrt(int x);