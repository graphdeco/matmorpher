#include "Morpher.h"
#include "Rendering/Texture.h"
#include "Rendering/Program.h"
#include "MathUtils.h"
#include "ComputeShader.h"
#include "NormalDetails.h"
#include <numeric>
#include <iostream>
#include <chrono>
#include <vector>


MorphableMaterial::MorphableMaterial(Material& mat)
: Material(mat) {
    static Gaussianizer gaussianizer;
    static HeightFactor heightFactorCompute;
    static NormalDetails normalDetailsCompute;

    auto startTime = std::chrono::system_clock::now();
    std::cout << "Gaussianizing " << mat.path() << std::endl;
    
    auto res = gaussianizer.gaussianize(mat.color);
    gcolor = res.first;
    invCDF = res.second;
    
    auto endTime = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    std::cout << "Gaussianizing: " << duration << " ms" << std::endl;


    startTime = std::chrono::system_clock::now();
    std::cout << "Computing height factor for " << mat.path() << std::endl;
    
    heightFactor = heightFactorCompute.run(mat);

    endTime = std::chrono::system_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    std::cout << "Height factor: " << heightFactor << " (" << duration << " ms)" << std::endl;


    startTime = std::chrono::system_clock::now();
    std::cout << "Computing normal details for " << mat.path() << std::endl;
    
    detailNormal = normalDetailsCompute.run(mat.normal, mat.height, heightFactor);

    endTime = std::chrono::system_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    std::cout << "Normal details: " << duration << " ms" << std::endl;
}

Morpher::Morpher(const std::string path1, const std::string path2, const std::string warppath)
:   mat1_(path1), mat2_(path2), morphableMat1(mat1_), morphableMat2(mat2_),
    displace_(1024, 1024, GL_RGBA32F, GL_RGB, GL_FLOAT),
    renderer_(1024, 1024, GL_RGBA32F, GL_RGB, GL_FLOAT)
 {
    warpmap = std::make_shared<WarpgridTexture>(warppath);

    displace_.addShader("../src/Shaders/displace.vert", GL_VERTEX_SHADER);
    displace_.addShader("../src/Shaders/displace.frag", GL_FRAGMENT_SHADER);
    displace_.link();

    renderer_.addShader("../src/Shaders/matmorpher.vert", GL_VERTEX_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.tesc", GL_TESS_CONTROL_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.tese", GL_TESS_EVALUATION_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.frag", GL_FRAGMENT_SHADER);
    renderer_.link();

    plane128_.setup();
}

void Morpher::update(SPtr<Texture> mixmap) {
    glBindTextureUnit(0, warpmap->id());
    glBindTextureUnit(1, mixmap->id());
    displace_.draw(plane128_);
}

void Morpher::reloadShaders() {
    displace_.reloadShaders();
    renderer_.reloadShaders();
}

void Morpher::bindTextures(SPtr<Texture> mixmap) const {
    glBindTextureUnit(0,  displacement()->id());
    glBindTextureUnit(1,  mixmap->id());

    glBindTextureUnit(2,  morphableMat1.gcolor->id());
    glBindTextureUnit(3,  morphableMat1.invCDF->id());
    glBindTextureUnit(4,  morphableMat1.metallic->id());
    glBindTextureUnit(5,  morphableMat1.roughness->id());
    glBindTextureUnit(6,  morphableMat1.height->id());
    glBindTextureUnit(7,  morphableMat1.normal->id());
    glBindTextureUnit(8,  morphableMat1.detailNormal->id());

    glBindTextureUnit(9,  morphableMat2.gcolor->id());
    glBindTextureUnit(10, morphableMat2.invCDF->id());
    glBindTextureUnit(11, morphableMat2.metallic->id());
    glBindTextureUnit(12, morphableMat2.roughness->id());
    glBindTextureUnit(13, morphableMat2.height->id());
    glBindTextureUnit(14, morphableMat2.normal->id());
    glBindTextureUnit(15, morphableMat2.detailNormal->id());

    glBindTextureUnit(16, warpmap->id());
}

// Morpher::Morpher(const std::string path1, const std::string path2, const std::string warppath)
// : colorCompute_("../src/Shaders/morph_color.comp"),
//   mat1(path1), mat2(path2) {

//     warpmap = std::make_shared<WarpgridTexture>(warppath);

//     morphed_.color = std::make_shared<Texture>(mat1.color->width(), mat1.color->height(), GL_RGBA8);
//     morphed_.gcolor = std::make_shared<Texture>(mat1.color->width(), mat1.color->height(), GL_RGBA8);
//     morphed_.metallic = std::make_shared<Texture>(mat1.metallic->width(), mat1.metallic->height(), GL_R8);
//     morphed_.roughness = std::make_shared<Texture>(mat1.roughness->width(), mat1.roughness->height(), GL_R8);
// }

// void Morpher::gaussianize() {
//     Gaussianizer gaussianizer;

//     auto startTime = std::chrono::system_clock::now();

//     std::cout << "Gaussianizing " << mat1.path << std::endl;
//     auto res1 = gaussianizer.gaussianize(mat1.color);
//     mat1.gcolor = res1.first;
//     invCDF1 = res1.second;
    
//     std::cout << "Gaussianizing " << mat2.path << std::endl;
//     auto res2 = gaussianizer.gaussianize(mat2.color);
//     mat2.gcolor = res2.first;
//     invCDF2 = res2.second;
    
//     auto endTime = std::chrono::system_clock::now();
//     auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
//     std::cout << "Gaussianizing: " << duration << " ms" << std::endl;

//     colorCompute_.configure(mat1.gcolor->width(), mat1.gcolor->height(), 1);
// }

// void Morpher::computeHeightFactors() {
//     HeightFactor hf;

//     auto startTime = std::chrono::system_clock::now();

//     std::cout << "Computing height factor for " << mat1.path << std::endl;
//     float hf1 = hf.run(mat1);
//     std::cout << "Height factor: " << hf1 << std::endl;

//     std::cout << "Computing height factor for " << mat2.path << std::endl;
//     float hf2 = hf.run(mat2);
//     std::cout << "Height factor: " << hf2 << std::endl;

//     auto endTime = std::chrono::system_clock::now();
//     auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
//     std::cout << "Height factor compute: " << duration << " ms" << std::endl;
// }

// const Material& Morpher::morphed(GLuint mixTexture) {
//     morphed_.height = mat1.height;
//     morphed_.normal = mat1.normal;

//     glBindImageTexture(0, morphed_.gcolor->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA8);
//     glBindImageTexture(1, morphed_.color->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA8);
//     glBindImageTexture(2, morphed_.metallic->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_R8);
//     glBindImageTexture(3, morphed_.roughness->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_R8);
//     glBindTextureUnit( 4, mat1.gcolor->id());
//     glBindTextureUnit( 5, mat2.gcolor->id());
//     glBindTextureUnit( 6, warpmap->id());
//     glBindTextureUnit( 7, invCDF1->id());
//     glBindTextureUnit( 8, invCDF2->id());
//     glBindTextureUnit( 9, mat1.metallic->id());
//     glBindTextureUnit( 10, mat2.metallic->id());
//     glBindTextureUnit( 11, mat1.roughness->id());
//     glBindTextureUnit( 12, mat2.roughness->id());
//     glBindTextureUnit( 13, mixTexture);
//     colorCompute_.setBool("ycbcr", false);
//     colorCompute_.dispatch();
//     // glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

//     return morphed_;
// }

// void Morpher::reloadShaders() {
//     colorCompute_.reloadShaders();
// }