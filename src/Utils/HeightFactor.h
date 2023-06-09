#pragma once

#include "ComputeShader.h"
#include "Rendering/Material.h"

class HeightFactor {
private:
    ComputeShader compute_;

public:
    HeightFactor();
    float run(const Material& mat);
};