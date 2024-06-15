#pragma once

#include "Rendering/Program.hpp"
#include "Rendering/Texture.hpp"
#include "Utils/Common.hpp"

/// @brief Gaussianizes the given image texture.
/// @param image The input color (image) texture.
/// @param ycbcr Whether or to use YCbCr color space.
/// @return A pair <gaussianed image texture, inverse CDF texture>.
std::pair<SPtr<Texture2D>, SPtr<Texture2D>> gaussianize(const Texture2D& image, bool ycbcr=false);
