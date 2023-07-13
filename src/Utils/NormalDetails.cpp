#include "NormalDetails.h"
#include <iostream>

NormalDetails::NormalDetails()
: compute_("../src/Shaders/normals.comp")
{

}

std::shared_ptr<Texture> NormalDetails::run(
    std::shared_ptr<Texture> normal,
    std::shared_ptr<Texture> hmr,
    float hf) const {

    if(hmr->width() != normal->width() || hmr->height() != normal->height()){
        std::cerr << "Height map and normal map don't have the same dimensions" << std::endl;
        throw std::runtime_error("Texture dimension mismatch");
    }

    const int w = hmr->width();
    const int h = hmr->height();
    auto details = std::make_shared<Texture>(w, h, GL_RGBA32F);

    glBindTextureUnit( 0, hmr->id());
    glBindTextureUnit( 1, normal->id());
    glBindImageTexture(2, details->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    compute_.setFloat("hf", hf);
    compute_.setVec2("textureSize", glm::vec2(static_cast<float>(w), static_cast<float>(h)));
    compute_.dispatch(w/32, h/32, 1);

    return details;
}