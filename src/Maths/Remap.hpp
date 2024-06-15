#pragma once

#include <vector>

/// @brief Scales the values to be in range 0-1 and add up to 1, with one index fixed.
/// @param values The values to remap.
/// @param fixed_index The position in the array of the value to not change.
/// @param error The tolerance on the distance from 1 of the sum.
/// @param max_iters The maximu number of internal iterations.
void remap01(std::vector<float>& values, unsigned int fixed_index, float error, int max_iters);
