#include "Utils.hpp"
#include <set>

int isqrt(int x) {
    if (x <= 1)
        return x;
    int i = 1;
    while (i*i <= x)
        i++;
    return i - 1;
}
