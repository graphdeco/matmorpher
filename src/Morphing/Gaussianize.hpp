#pragma once

#include "Rendering/Program.hpp"
#include "Rendering/Texture.hpp"

using TexPtr = std::shared_ptr<Texture2D>;

std::pair<TexPtr, TexPtr> gaussianize(const Texture2D& image, bool ycbcr=false);
