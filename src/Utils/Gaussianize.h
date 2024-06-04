#pragma once

#include "MathUtils.h"
#include "Color.h"
#include "Rendering/Program.h"
#include "Rendering/Texture.h"

using TexPtr = std::shared_ptr<Texture>;

class Gaussianizer {
private:
    Program compute_;

public:
    Gaussianizer();
    std::pair<TexPtr, TexPtr> run(TexPtr image, bool ycbcr=false) const;
};