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

std::set<int> divisors(int n){
    std::set<int> divs;
    int r = isqrt(n) + 1;
    for(int i = 1; i < r; i++){
        if(n % i == 0) {
            divs.insert(i);
            divs.insert(n/i);
        }
    }
    return divs;
}