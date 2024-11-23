#pragma once

#include "Utils/Common.hpp"
#include "Texture.hpp"
#include "Skybox.hpp"

class IBL
{
public:
    IBL(const Skybox& skybox);
    SPtr<Cubemap> irradiance_map() const { return irradiance_; }
    SPtr<Cubemap> prefilter_map() const { return prefilter_; }
    SPtr<Texture2D> brdf_lut() const { return brdf_lut_; }

private:
    SPtr<Cubemap> irradiance_;
    SPtr<Cubemap> prefilter_;
    SPtr<Texture2D> brdf_lut_;

    void generate_irradiance_map(const Skybox& skybox);
    void generate_prefilter_map(const Skybox& skybox);
};