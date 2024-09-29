#pragma once

#include "Utils/Common.hpp"
#include "Texture.hpp"
#include "Skybox.hpp"

class IBL
{
public:
    IBL(const Skybox& skybox);
    SPtr<Cubemap> irradiance() const { return irradiance_; }

private:
    SPtr<Cubemap> irradiance_;
};