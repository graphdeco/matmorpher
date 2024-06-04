#pragma once

#include "ComputeShader.h"
#include "Rendering/Texture.h"
#include "Morpher.h"
#include <memory>

using TexPtr = std::shared_ptr<Texture>;

class NormalDetails {
private:
    ComputeShader compute_;

public:
    NormalDetails();
    TexPtr run(TexPtr normal, TexPtr height, float hf) const;
};