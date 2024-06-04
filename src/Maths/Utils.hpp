#include <algorithm>
#include <set>

template<typename T>
T clamp(T val, T min, T max) {
    return std::min(std::max(val, min), max);
}

int isqrt(int x);
std::set<int> divisors(int n);