#include <iostream>

#include "NormalDetails.hpp"
#include "ComputeShader.hpp"
#include "Utils/Common.hpp"


SPtr<Texture2D> get_normal_details(const Texture2D& normal, const Texture2D& hmr, float height_factor) {
    ASSERT(normal.is_size_pow2(), "Normal size must be power of 2.");
    ASSERT(hmr.is_size_pow2(), "HMR size must be power of 2.");

    static ComputeShader compute_shader("../src/Shaders/normals.comp");

    if(hmr.width() != normal.width() || hmr.height() != normal.height()){
        ERROR("Height map and normal map don't have the same dimensions");
    }

    const GLsizei w = hmr.width();
    const GLsizei h = hmr.height();
    auto details = std::make_shared<Texture2D>(w, h, GL_RGBA32F);

    glBindTextureUnit(0, hmr.id());
    glBindTextureUnit(1, normal.id());
    glBindImageTexture(2, details->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    compute_shader["hf"] = height_factor;
    compute_shader["textureSize"] = glm::vec2((float)w, (float)h);
    compute_shader.use();
    glDispatchCompute(w/32, h/32, 1);

    return details;
}