#include "Morpher.h"
#include "Rendering/Texture.h"
#include "Rendering/Program.h"
#include "MathUtils.h"
#include "ComputeShader.h"
#include <numeric>
#include <iostream>
#include <chrono>
#include <vector>


Morpher::Morpher(const std::string path1, const std::string path2, const std::string warppath)
: mat1(path1), mat2(path2) {

    warpmap = std::make_shared<WarpgridTexture>(warppath);

    gaussFBO_ = std::make_shared<FBO>(mat1.color->width(), mat1.color->height(), GL_RGBA32F, GL_RGB, GL_FLOAT);
    gaussMixer_.addShader("../src/Shaders/morpher/displace.vert", GL_VERTEX_SHADER);
    gaussMixer_.addShader("../src/Shaders/morpher/morph_gauss.frag", GL_FRAGMENT_SHADER);
    gaussMixer_.link();
    morphed_.gcolor = gaussFBO_->texture();

    colorFBO_ = std::make_shared<FBO>(mat1.color->width(), mat1.color->height(), GL_RGBA32F, GL_RGB, GL_FLOAT);
    colorRevert_.addShader("../src/Shaders/simple.vert", GL_VERTEX_SHADER);
    colorRevert_.addShader("../src/Shaders/morpher/gauss_to_color.frag", GL_FRAGMENT_SHADER);
    colorRevert_.link();
    morphed_.color = colorFBO_->texture();

    metallicFBO_ = std::make_shared<FBO>(mat1.metallic->width(), mat1.metallic->height(), GL_RGBA32F, GL_RGB, GL_FLOAT);
    metallicMixer_.addShader("../src/Shaders/morpher/displace.vert", GL_VERTEX_SHADER);
    metallicMixer_.addShader("../src/Shaders/morpher/morph_metallic.frag", GL_FRAGMENT_SHADER);
    metallicMixer_.link();
    morphed_.metallic = metallicFBO_->texture();

    roughnessFBO_ = std::make_shared<FBO>(mat1.metallic->width(), mat1.metallic->height(), GL_RGBA32F, GL_RGB, GL_FLOAT);
    roughnessMixer_.addShader("../src/Shaders/morpher/displace.vert", GL_VERTEX_SHADER);
    roughnessMixer_.addShader("../src/Shaders/morpher/morph_roughness.frag", GL_FRAGMENT_SHADER);
    roughnessMixer_.link();
    morphed_.roughness = roughnessFBO_->texture();

    heightFBO_ = std::make_shared<FBO>(mat1.metallic->width(), mat1.metallic->height(), GL_RGBA32F, GL_RGB, GL_FLOAT);
    heightMixer_.addShader("../src/Shaders/morpher/displace.vert", GL_VERTEX_SHADER);
    heightMixer_.addShader("../src/Shaders/morpher/morph_height.frag", GL_FRAGMENT_SHADER);
    heightMixer_.link();
    morphed_.height = heightFBO_->texture();

    normalFBO_ = std::make_shared<FBO>(mat1.metallic->width(), mat1.metallic->height(), GL_RGBA8, GL_RGB, GL_FLOAT);
    normalMixer_.addShader("../src/Shaders/morpher/displace.vert", GL_VERTEX_SHADER);
    normalMixer_.addShader("../src/Shaders/morpher/morph_normal.frag", GL_FRAGMENT_SHADER);
    normalMixer_.link();
    morphed_.normal = normalFBO_->texture();

    plane_.setup();
}

void Morpher::gaussianize() {
    Gaussianizer gaussianizer;

    auto startTime = std::chrono::system_clock::now();

    std::cout << "Gaussianizing " << mat1.path << std::endl;
    auto res1 = gaussianizer.gaussianize(mat1.color);
    mat1.gcolor = res1.first;
    invCDF1 = res1.second;
    
    std::cout << "Gaussianizing " << mat2.path << std::endl;
    auto res2 = gaussianizer.gaussianize(mat2.color);
    mat2.gcolor = res2.first;
    invCDF2 = res2.second;
    
    auto endTime = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    std::cout << "Gaussianizing: " << duration << " ms" << std::endl;
}

void Morpher::computeHeightFactors() {
    HeightFactor hf;

    auto startTime = std::chrono::system_clock::now();

    std::cout << "Computing height factor for " << mat1.path << std::endl;
    hf1_ = hf.run(mat1);
    std::cout << "Height factor: " << hf1_ << std::endl;

    std::cout << "Computing height factor for " << mat2.path << std::endl;
    hf2_ = hf.run(mat2);
    std::cout << "Height factor: " << hf2_ << std::endl;

    auto endTime = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    std::cout << "Height factor compute: " << duration << " ms" << std::endl;
}

const Material& Morpher::morphed(GLuint mixTexture) {
    // morphed_.normal = mat1.normal;

    glBindTextureUnit(0, warpmap->id());
    glBindTextureUnit(1, mixTexture);

    gaussFBO_->bind();
    glBindTextureUnit(2, mat1.gcolor->id());
    glBindTextureUnit(3, mat2.gcolor->id());
    gaussMixer_.use();
    gaussMixer_.setBool("ycbcr", false);
    plane_.draw();
    gaussFBO_->unbind();

    colorFBO_->bind();
    glBindTextureUnit(2, gaussFBO_->texture()->id());
    glBindTextureUnit(3, invCDF1->id());
    glBindTextureUnit(4, invCDF2->id());
    colorRevert_.use();
    colorRevert_.setBool("ycbcr", false);
    plane_.draw();
    colorFBO_->unbind();

    metallicFBO_->bind();
    glBindTextureUnit(2, mat1.metallic->id());
    glBindTextureUnit(3, mat2.metallic->id());
    metallicMixer_.use();
    plane_.draw();
    metallicFBO_->unbind();

    roughnessFBO_->bind();
    glBindTextureUnit(2, mat1.roughness->id());
    glBindTextureUnit(3, mat2.roughness->id());
    roughnessMixer_.use();
    plane_.draw();
    roughnessFBO_->unbind();

    heightFBO_->bind();
    glBindTextureUnit(2, mat1.height->id());
    glBindTextureUnit(3, mat2.height->id());
    heightMixer_.use();
    plane_.draw();
    heightFBO_->unbind();

    normalFBO_->bind();
    glBindTextureUnit(2, mat1.height->id());
    glBindTextureUnit(3, mat2.height->id());
    glBindTextureUnit(4, mat1.normal->id());
    glBindTextureUnit(5, mat2.normal->id());
    glBindTextureUnit(6, heightFBO_->texture()->id());
    normalMixer_.setFloat("hf_1", hf1_);
    normalMixer_.setFloat("hf_2", hf2_);
    normalMixer_.setFloat("textureSize", 4096.f);
    normalMixer_.use();
    plane_.draw();
    normalFBO_->unbind();

    return morphed_;
}

void Morpher::reloadShaders() {
    gaussMixer_.reloadShaders();
    colorRevert_.reloadShaders();
    metallicMixer_.reloadShaders();
    roughnessMixer_.reloadShaders();
    heightMixer_.reloadShaders();
    normalMixer_.reloadShaders();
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