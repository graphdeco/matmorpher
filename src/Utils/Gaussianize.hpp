#pragma once

#include "Rendering/Program.hpp"
#include "Rendering/Texture.hpp"

using TexPtr = std::shared_ptr<Texture>;

std::pair<TexPtr, TexPtr> gaussianize(const Texture& image, bool ycbcr=false);
