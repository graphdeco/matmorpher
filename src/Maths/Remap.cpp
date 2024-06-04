#include <vector>
#include <numeric>

#include "Utils.hpp"

void remap01(std::vector<float>& values, unsigned int fixed_index, float error, int max_iters) {
    for(int iter = 0; iter < max_iters; iter++) {
        float sum = std::accumulate(values.begin(), values.end(), 0.f);
        if(std::abs(sum - 1.f) <= error) return;

        int count = 0;
        for(unsigned int i = 0; i < values.size(); i++){
            if(i == fixed_index) continue;
            float v = values[i];
            if((sum > 1.f && v > 0.f) ||
               (sum < 1.f && v < 1.f)){
                count++;
            }
        }

        float adjust = (1.f - sum) / static_cast<float>(count);
        for(unsigned int i = 0; i < values.size(); i++){
            if(i == fixed_index) continue;
            float new_val = values[i] + adjust;
            values[i] = clamp(new_val, 0.f, 1.f);
        }
    }
}