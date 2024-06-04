#include <numeric>
#include <iostream>
#include <chrono>
#include <vector>
#include <fstream>

#include "Morpher.hpp"
#include "Rendering/Texture.hpp"
#include "Rendering/Program.hpp"
#include "Maths/Utils.hpp"
#include "ComputeShader.hpp"
#include "NormalDetails.hpp"
#include "Error.hpp"
#include "Viewport.hpp"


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
: Texture2D() {
    std::ifstream file(path);
    if(!file.is_open()) {
        std::cerr << "Couldn't open file " << path << std::endl;
        throw std::runtime_error("Failed to open wrapgrid");
    }

    GLsizei nvertices;
    file >> nvertices;

    GLsizei width = isqrt(nvertices);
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

const size_t Morpher::max_num_materials = 4;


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

void Morpher::update(const Texture2D& mixmap) {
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

void Morpher::draw(const PatchedMesh& mesh, const Texture2D& mixmap) const {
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
