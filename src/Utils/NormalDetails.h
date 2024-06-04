#pragma once

#include "ComputeShader.h"
#include "Rendering/Texture.h"
#include "Morpher.h"
#include <memory>

using TexPtr = std::shared_ptr<Texture>;

TexPtr get_normal_details(const Texture& normal, const Texture& hmr, float height_factor);
