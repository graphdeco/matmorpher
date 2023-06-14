#pragma once

#include "ComputeShader.h"
#include "Rendering/Texture.h"
#include "Morpher.h"
#include <memory>


class NormalDetails {
private:
    ComputeShader compute_;

public:
    NormalDetails();
    std::shared_ptr<Texture> run(
        std::shared_ptr<Texture> normal,
        std::shared_ptr<Texture> height,
        float hf) const;
};