#pragma once

#include "ComputeShader.hpp"
#include "Rendering/Texture.hpp"
#include "Morpher.hpp"
#include <memory>

using TexPtr = std::shared_ptr<Texture>;

TexPtr get_normal_details(const Texture& normal, const Texture& hmr, float height_factor);
