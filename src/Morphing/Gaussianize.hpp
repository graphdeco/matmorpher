#pragma once

#include "Rendering/Program.hpp"
#include "Rendering/Texture.hpp"
#include "Utils/Common.hpp"

std::pair<SPtr<Texture2D>, SPtr<Texture2D>> gaussianize(const Texture2D& image, bool ycbcr=false);
