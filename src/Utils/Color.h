#pragma once

#include "glm/glm.hpp"

double sRGB2Linear(double sRGBColor);

double Linear2sRGB(double linearColor);

// input: [0, 1]
// output : [0, 1]
glm::dvec3 RGB2YCbCr(glm::dvec3 in);

// input: [0, 1]
// output : [0, 1]
glm::dvec3 YCbCr2RGB(glm::dvec3 in);