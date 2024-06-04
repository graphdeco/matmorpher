#include <numeric>
#include <iostream>
#include <chrono>
#include <vector>
#include <fstream>

#include "Morpher.h"
#include "Rendering/Texture.h"
#include "Rendering/Program.h"
#include "MathUtils.h"
#include "ComputeShader.h"
#include "NormalDetails.h"
#include "Error.h"
#include "Viewport.h"


MorphableMaterial::MorphableMaterial(const std::string name)
: Material(name) {
    namespace chr = std::chrono;
    
    chr::system_clock::time_point start_time, end_time;
    long long duration;
    const auto start_recording = [&start_time]() {
        start_time = chr::system_clock::now();
    };
    const auto stop_recording = [&start_time, &end_time, &duration]() {
        end_time = chr::system_clock::now();
        auto elapsed = end_time - start_time;
        auto millis = chr::duration_cast<chr::milliseconds>(elapsed);
        duration = millis.count();
    };

    std::cout << "Gaussianizing " << name << std::endl;
    start_recording();
    auto res = gaussianize(*color_);
    gcolor_ = res.first;
    invCDF_ = res.second;
    stop_recording();
    std::cout << "Gaussianizing: " << duration << " ms" << std::endl;

    std::cout << "Computing height factor for " << name_ << std::endl;
    start_recording();
    height_factor_ = compute_height_factor(*this);
    stop_recording();
    std::cout << "Height factor: " << height_factor_ << " (" << duration << " ms)" << std::endl;

    std::cout << "Computing normal details for " << name_ << std::endl;
    start_recording();
    detail_normal_ = get_normal_details(*normal_, *hmr_, height_factor_);
    stop_recording();
    std::cout << "Normal details: " << duration << " ms" << std::endl;
}


WarpgridTexture::WarpgridTexture(const fs::path path)
: Texture() {
    std::ifstream file(path);
    if(!file.is_open()) {
        std::cerr << "Couldn't open file " << path << std::endl;
        throw std::runtime_error("Failed to open wrapgrid");
    }

    GLsizei nvertices;
    file >> nvertices;

    GLsizei width = floorSqrt(nvertices);
    GLsizei height = width;

    std::cout << "Loading warp grid of size "
              << width << "x" << height
              << " into texture " << id_ << std::endl;

    std::vector<GLfloat> points;
    points.reserve(2 * nvertices);

    GLfloat x, y;
    while(file >> x >> y){
        points.push_back(x);
        points.push_back(y);
    }

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureStorage2D(id_, 1, GL_RG32F, width, height);
    glTextureSubImage2D(id_, 0, 0, 0, width, height, GL_RG, GL_FLOAT, points.data());
}


static const GLsizei inverse_map_size = 256;
static const size_t max_num_materials = 4;


static Pair P(int i, int j) { return std::make_pair(i, j); };

Morpher::Morpher(const std::vector<std::string>& mat_names)
: renderer_({
        Shader::vert("../src/Shaders/matmorpher.vert"),
        Shader::tesc("../src/Shaders/matmorpher.tesc"),
        Shader::tese("../src/Shaders/matmorpher.tese"),
        Shader::frag("../src/Shaders/matmorpher.frag")
    }),
    plane128_(128),
    warp_inverter_({
        Shader::vert("../src/Shaders/inverse.vert"),
        Shader::frag("../src/Shaders/inverse.frag")
    })
{
    if(mat_names.size() > max_num_materials) {
        ERROR("Cannot handle more than " + std::to_string(max_num_materials) + " materials");
    }
    if(mat_names.size() < 2) {
        ERROR("Morphing requires at least two materials");
    }

    for(const std::string& name : mat_names){
        materials_.emplace_back(name);
    }

    for(int i = 0; i < mat_names.size()-1; i++){
        for(int j = i+1; j < mat_names.size(); j++){
            const auto& ni = mat_names[i];
            const auto& nj = mat_names[j];
            fs::path path = Material::materials_base_path / ("warp_" + ni + "_" + nj + ".txt");
            warpmaps_.emplace(P(i, j), path);
        }
    }

    for(int i = 0; i < mat_names.size(); i++){
        for(int j = 0; j < mat_names.size(); j++){
            if(i == j) continue;

            auto warp_inverse = std::make_shared<FBO>(inverse_map_size, inverse_map_size);
            warp_inverse->add_color(0, GL_RGBA32F);
            warp_inverses_.emplace(P(i, j), warp_inverse);
        }
    }

    init_shaders();
}

void Morpher::update(const Texture& mixmap) {
    set_viewport(0, 0, inverse_map_size, inverse_map_size);

    glUseProgram(warp_inverter_.id());
    warp_inverter_["resolution"] = glm::vec2((float)inverse_map_size);

    glBindTextureUnit(0, mixmap.id());

    for(int i = 0; i < materials_.size(); i++){
        for(int j = 0; j < materials_.size(); j++){
            if(i == j) continue;
            
            auto& warp_inverse = *warp_inverses_.at(P(i, j));
            auto& warpmap = warpmaps_.at(i < j ? P(i, j) : P(j, i));

            glBindTextureUnit(1, warpmap.id());
            warp_inverter_["channel"] = j;
            warp_inverter_["reverse"] = i > j;
            glBindFramebuffer(GL_FRAMEBUFFER, warp_inverse.id());
            plane128_.draw();
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUseProgram(0);

    glBindTextureUnit(0, 0);
    glBindTextureUnit(1, 0);

    restore_viewport();
}

void Morpher::draw(const PatchedMesh& mesh, const Texture& mixmap) const {
    glBindTextureUnit(0,  mixmap.id());

    GLuint unit = 1;
    for(int i = 0; i < materials_.size(); i++){
        for(int j = 0; j < materials_.size(); j++){
            if(i == j) continue;
            glBindTextureUnit(unit, warp_inverses_.at(P(i, j))->color(0).id());
            unit++;
        }
    }
    
    int n = max_num_materials;
    GLuint start = n*(n-1)+1;
    for(int i = 0; i < materials_.size(); i++){
        const auto& mat = materials_[i];
        glBindTextureUnit(start + n*0 + i, mat.gcolor().id());
        glBindTextureUnit(start + n*1 + i, mat.invCDF().id());
        glBindTextureUnit(start + n*2 + i, mat.hmr().id());
        glBindTextureUnit(start + n*3 + i, mat.detail_normal().id());
    }

    renderer_["model"] = mesh.matrix();

    glUseProgram(renderer_.id());
    mesh.draw();
    glUseProgram(0);
}

void Morpher::reload_shaders() {
    renderer_.reload();
    warp_inverter_.reload();
    init_shaders();
}

void Morpher::init_shaders() {
    std::vector<float> height_factors;
    for(const auto& mat : materials_) {
        height_factors.push_back(mat.height_factor());
    }
    renderer_["hfs"] = height_factors;
    renderer_["numMaterials"] = (GLint)num_materials();
}

// void Morpher::updateInverse(SPtr<FBO> inv, SPtr<WarpgridTexture> warpmap, int channel, bool reverse){
//     glBindTextureUnit(1, warpmap->id());
//     inverse_.setInt("channel", channel);
//     inverse_.setBool("reverse", reverse);
//     inverse_.setVec2("resolution", glm::vec2(static_cast<float>(inverseSize)));
//     inv->bind();
//     plane128_.draw();
//     inv->unbind();
// }

// void Morpher::update(SPtr<Texture> mixmap) {
//     glBindTextureUnit(0, mixmap->id());
//     inverse_.use();
//     for(int i = 0; i < mats_.size(); i++){
//         for(int j = 0; j < mats_.size(); j++){
//             if(i == j) continue;
//             auto pInv = P(i, j);
//             auto pMap = i < j ? P(i, j) : P(j, i);
//             updateInverse(warpInverses_.at(pInv), warpmaps.at(pMap), j, i > j);
//         }
//     }
// }

// void Morpher::reloadShaders() {
//     inverse_.reloadShaders();
//     renderer_.reloadShaders();
// }

// void Morpher::bindTextures(SPtr<Texture> mixmap) const {
//     glBindTextureUnit(0,  mixmap->id());

//     GLuint unit = 1;
//     for(int i = 0; i < mats_.size(); i++){
//         for(int j = 0; j < mats_.size(); j++){
//             if(i == j) continue;
//             glBindTextureUnit(unit, warpInverses_.at(P(i, j))->texture()->id());
//             unit++;
//         }
//     }
    
//     int n = maxNumOfMaterials;
//     GLuint start = n*(n-1)+1;
//     for(int i = 0; i < mats_.size(); i++){
//         glBindTextureUnit(start + n*0 + i, mats_[i].gcolor->id());
//         glBindTextureUnit(start + n*1 + i, mats_[i].invCDF->id());
//         glBindTextureUnit(start + n*2 + i, mats_[i].hmr->id());
//         glBindTextureUnit(start + n*3 + i, mats_[i].detailNormal->id());
//     }
// }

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