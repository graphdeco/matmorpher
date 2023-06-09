#pragma once

#include "MathUtils.h"
#include "Color.h"
#include "Rendering/Program.h"
#include "Rendering/Texture.h"

#include <iostream>
#include <numeric>
#include <chrono>

class Gaussianizer {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

    Program compute_;

public:
    Gaussianizer();
    std::pair<SPtr<Texture>, SPtr<Texture>> gaussianize(std::shared_ptr<Texture> image, bool ycbcr=false) const;
};