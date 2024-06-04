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

namespace chr = std::chrono;


MorphableMaterial::MorphableMaterial(const std::string name)
: Material(name) {
    chr::system_clock::time_point startTime, endTime;
    long long duration;
    const auto startRecording = [&startTime]() {
        startTime = chr::system_clock::now();
    };
    const auto stopRecording = [&startTime, &endTime, &duration]() {
        endTime = chr::system_clock::now();
        auto elapsed = endTime - startTime;
        auto millis = chr::duration_cast<chr::milliseconds>(elapsed);
        duration = millis.count();
    };

    static Gaussianizer gaussianizer; // Lazy initialization of compute shaders
    std::cout << "Gaussianizing " << name << std::endl;
    startRecording();
    auto res = gaussianizer.run(color);
    gcolor = res.first;
    invCDF = res.second;
    stopRecording();
    std::cout << "Gaussianizing: " << duration << " ms" << std::endl;

    static HeightFactor heightFactorCompute;
    std::cout << "Computing height factor for " << name_ << std::endl;
    startRecording();
    heightFactor = heightFactorCompute.run(*this);
    stopRecording();
    std::cout << "Height factor: " << heightFactor << " (" << duration << " ms)" << std::endl;

    static NormalDetails normalDetailsCompute;
    std::cout << "Computing normal details for " << name_ << std::endl;
    startRecording();
    detailNormal = normalDetailsCompute.run(normal, hmr, heightFactor);
    stopRecording();
    std::cout << "Normal details: " << duration << " ms" << std::endl;
}

static Pair P(int i, int j){
    return std::make_pair(i, j);
};

static const GLuint inverseSize = 256;
static const int maxNumOfMaterials = 4;

Morpher::Morpher(const std::vector<std::string>& matNames)
: renderer_(1024, 1024, GL_RGBA32F, GL_RGB, GL_FLOAT)
{
    if(matNames.size() > maxNumOfMaterials) {
        std::cerr << "Cannot handle more than " << maxNumOfMaterials << " materials" << std::endl;
        throw std::runtime_error("Too many materials");
    }

    for(const std::string& name : matNames){
        mats_.emplace_back(name);
    }

    for(int i = 0; i < matNames.size()-1; i++){
        for(int j = i+1; j < matNames.size(); j++){
            const std::string& ni = matNames[i];
            const std::string& nj = matNames[j];
            fs::path path = Material::materialsBasePath / ("warp_" + ni + "_" + nj + ".txt");
            warpmaps.emplace(P(i, j), std::make_shared<WarpgridTexture>(path));
        }
    }

    for(int i = 0; i < matNames.size(); i++){
        for(int j = 0; j < matNames.size(); j++){
            if(i == j) continue;
            warpInverses_.emplace(P(i, j), std::make_shared<FBO>(inverseSize, inverseSize, GL_RGBA32F, GL_RGB, GL_FLOAT));
        }
    }

    inverse_.addShader("../src/Shaders/inverse.vert", GL_VERTEX_SHADER);
    inverse_.addShader("../src/Shaders/inverse.frag", GL_FRAGMENT_SHADER);
    inverse_.link();

    renderer_.addShader("../src/Shaders/matmorpher.vert", GL_VERTEX_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.tesc", GL_TESS_CONTROL_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.tese", GL_TESS_EVALUATION_SHADER);
    renderer_.addShader("../src/Shaders/matmorpher.frag", GL_FRAGMENT_SHADER);
    renderer_.onReload = [&](){
        renderer_.setInt("numMaterials", mats_.size());
        std::vector<float> hfs;
        for(auto& mat : mats_) {
            hfs.push_back(mat.heightFactor);
        }
        renderer_.setFloatArray("hfs", hfs.data(), hfs.size());
    };
    renderer_.link();

    plane128_.setup();
}

void Morpher::updateInverse(SPtr<FBO> inv, SPtr<WarpgridTexture> warpmap, int channel, bool reverse){
    glBindTextureUnit(1, warpmap->id());
    inverse_.setInt("channel", channel);
    inverse_.setBool("reverse", reverse);
    inverse_.setVec2("resolution", glm::vec2(static_cast<float>(inverseSize)));
    inv->bind();
    plane128_.draw();
    inv->unbind();
}

void Morpher::update(SPtr<Texture> mixmap) {
    glBindTextureUnit(0, mixmap->id());
    inverse_.use();
    for(int i = 0; i < mats_.size(); i++){
        for(int j = 0; j < mats_.size(); j++){
            if(i == j) continue;
            auto pInv = P(i, j);
            auto pMap = i < j ? P(i, j) : P(j, i);
            updateInverse(warpInverses_.at(pInv), warpmaps.at(pMap), j, i > j);
        }
    }
}

void Morpher::reloadShaders() {
    inverse_.reloadShaders();
    renderer_.reloadShaders();
}

void Morpher::bindTextures(SPtr<Texture> mixmap) const {
    glBindTextureUnit(0,  mixmap->id());

    GLuint unit = 1;
    for(int i = 0; i < mats_.size(); i++){
        for(int j = 0; j < mats_.size(); j++){
            if(i == j) continue;
            glBindTextureUnit(unit, warpInverses_.at(P(i, j))->texture()->id());
            unit++;
        }
    }
    
    int n = maxNumOfMaterials;
    GLuint start = n*(n-1)+1;
    for(int i = 0; i < mats_.size(); i++){
        glBindTextureUnit(start + n*0 + i, mats_[i].gcolor->id());
        glBindTextureUnit(start + n*1 + i, mats_[i].invCDF->id());
        glBindTextureUnit(start + n*2 + i, mats_[i].hmr->id());
        glBindTextureUnit(start + n*3 + i, mats_[i].detailNormal->id());
    }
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