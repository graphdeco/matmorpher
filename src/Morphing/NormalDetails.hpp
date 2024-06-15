#pragma once

#include "ComputeShader.hpp"
#include "Rendering/Texture.hpp"
#include "Morpher.hpp"

#include <memory>

SPtr<Texture2D> get_normal_details(const Texture2D& normal, const Texture2D& hmr, float height_factor);
