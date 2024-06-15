#pragma once

#include "ComputeShader.hpp"
#include "Rendering/Texture.hpp"
#include "Morpher.hpp"

#include <memory>

/// @brief Computes the normal details texture given the normal and height map
/// (in an HMR texture)
/// @param normal The normal map from which to extract details
/// @param hmr The HMR map containing the height map of the texture
/// @param height_factor The height factor of the geometry used for the initial
/// normal map creation
/// @return The normal details texture with the same size as the normal map and
/// GL_RGBA32F internal type
SPtr<Texture2D> get_normal_details(
    const Texture2D& normal,
    const Texture2D& hmr,
    float height_factor);
