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

int isqrt(int x);
