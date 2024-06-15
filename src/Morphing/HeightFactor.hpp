#pragma once

#include "ComputeShader.hpp"
#include "Rendering/Texture.hpp"

/// @brief Computes the height factor from the given normal and height map
/// @param normal The normal map
/// @param hmr The height map (combined inside an HMR texture)
/// @return The height factor for the given normal map.
float compute_height_factor(const Texture2D& normal, const Texture2D& hmr);
