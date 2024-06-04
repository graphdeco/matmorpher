#pragma once

#include "Rendering/Program.h"
#include "Rendering/Texture.h"

using TexPtr = std::shared_ptr<Texture>;

std::pair<TexPtr, TexPtr> gaussianize(const Texture& image, bool ycbcr=false);
