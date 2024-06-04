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
#include "Utils/Common.hpp"
#include "Rendering/Viewport.hpp"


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
    auto gauss_res = gaussianize(*color_);
    gauss_color_ = gauss_res.first;
    inverse_CDF_ = gauss_res.second;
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


SharedUniform::SharedUniform(Uniform& u1, Uniform& u2)
: u1_(&u1), u2_(&u2) {

}

SharedUniform::SharedUniform(Uniform& u1)
: u1_(&u1), u2_(std::nullopt) {

}


static const GLsizei inverse_map_size = 256;

const size_t Morpher::max_num_materials = 4;


static Pair P(int i, int j) { return std::make_pair(i, j); };

Morpher::Morpher(const std::vector<std::string>& mat_names, GLsizei width, GLsizei height)
: width_(width), height_(height),
    mat_names_(mat_names),
    renderer_gbuffer_({
        Shader::vert("../src/Shaders/matmorpher.vert"),
        Shader::tesc("../src/Shaders/matmorpher.tesc"),
        Shader::tese("../src/Shaders/matmorpher.tese"),
        Shader::frag("../src/Shaders/matmorpher_gbuffer.frag")
    }),
    renderer_shading_({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/matmorpher_shading.frag")
    }),
    gbuffer_fbo_("gbuffer"),
    warp_inverter_({
        Shader::vert("../src/Shaders/inverse.vert"),
        Shader::frag("../src/Shaders/inverse.frag")
    }),
    inverter_fbo_("inverter")
{
    if(num_materials() > max_num_materials) {
        ERROR("Cannot handle more than " + std::to_string(max_num_materials) + " materials");
    }
    if(num_materials() < 2) {
        ERROR("Morphing requires at least two materials");
    }

    std::vector<MorphableMaterial> materials;
    for(const std::string& name : mat_names){
        materials.emplace_back(name);
    }

    Texture2D& gcol_sample = materials.at(0).gauss_color();
    gauss_colors_ = std::make_shared<ArrayTexture2D>(
        gcol_sample.width(), gcol_sample.height(),
        (GLsizei)num_materials(), gcol_sample.internalformat());
    Texture2D& invCDF_sample = materials.at(0).inverse_CDF();
    inverse_CDFs_ = std::make_shared<ArrayTexture2D>(
        invCDF_sample.width(), invCDF_sample.height(),
        (GLsizei)num_materials(), invCDF_sample.internalformat()
    );
    Texture2D& hmr_sample = materials.at(0).hmr();
    hmrs_ = std::make_shared<ArrayTexture2D>(
        hmr_sample.width(), hmr_sample.height(),
        (GLsizei)num_materials(), hmr_sample.internalformat());
    Texture2D& detnorm_sample = materials.at(0).detail_normal();
    detail_normals_ = std::make_shared<ArrayTexture2D>(
        detnorm_sample.width(), detnorm_sample.height(),
        (GLsizei)num_materials(), detnorm_sample.internalformat()
    );

    height_factors_.reserve(num_materials());

    for(int i = 0; i < num_materials(); i++) {
        gauss_colors_->copy(  materials.at(i).gauss_color(),   i);
        inverse_CDFs_->copy(  materials.at(i).inverse_CDF(),   i);
        hmrs_->copy(          materials.at(i).hmr(),           i);
        detail_normals_->copy(materials.at(i).detail_normal(), i);

        height_factors_.push_back(materials.at(i).height_factor());
    }

    for(int i = 0; i < num_materials()-1; i++){
        for(int j = i+1; j < num_materials(); j++){
            const auto& ni = mat_names[i];
            const auto& nj = mat_names[j];
            fs::path path = Material::materials_base_path / ("warp_" + ni + "_" + nj + ".txt");
            warpmaps_.emplace(P(i, j), path);
        }
    }

    GLsizei num_inverses = (GLsizei)(num_materials() * num_materials());
    warp_inverses_ = std::make_shared<ArrayTexture2D>(
        inverse_map_size, inverse_map_size, num_inverses, GL_RGBA32F
    );

    GLint layer = 0;
    for(int i = 0; i < num_materials(); i++){
        for(int j = 0; j < num_materials(); j++){
            if(i == j) continue;

            inverter_fbo_.attach_color(layer, warp_inverses_, layer);
            inv_attachmts_.emplace(P(i, j), GL_COLOR_ATTACHMENT0 + layer);
            layer++;
        }
    }

    setup_gbuffer();
    init_shaders();
}

void Morpher::setup_gbuffer() {
    gbuffer_fbo_.add_color(0, width_, height_, GL_RGB32F);
    gbuffer_fbo_.add_color(1, width_, height_, GL_RG32F);
    gbuffer_fbo_.add_color(2, width_, height_, GL_RGB32F);
    gbuffer_fbo_.add_color(3, width_, height_, GL_R32F);
    gbuffer_fbo_.add_color(4, width_, height_, GL_R32F);
    gbuffer_fbo_.add_color(5, width_, height_, GL_RGB32F);
    gbuffer_fbo_.add_depth(width_, height_, GL_DEPTH_COMPONENT32F);
    
    static const GLenum bufs[] = {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1,
        GL_COLOR_ATTACHMENT2,
        GL_COLOR_ATTACHMENT3,
        GL_COLOR_ATTACHMENT4,
        GL_COLOR_ATTACHMENT5
    };
    glNamedFramebufferDrawBuffers(gbuffer_fbo_.id(), 6, bufs);
}

void Morpher::update(const Texture2D& mixmap) {
    static Plane plane128(128);

    set_viewport(0, 0, inverse_map_size, inverse_map_size);
    glUseProgram(warp_inverter_.id());
    glBindTextureUnit(0, mixmap.id());
    glBindFramebuffer(GL_FRAMEBUFFER, inverter_fbo_.id());
    for(int i = 0; i < num_materials(); i++){
        for(int j = 0; j < num_materials(); j++){
            if(i == j) continue;
            
            auto& warpmap = warpmaps_.at(i < j ? P(i, j) : P(j, i));

            warp_inverter_["channel"] = j;
            warp_inverter_["reverse"] = i > j;
            glBindTextureUnit(1, warpmap.id());
            glNamedFramebufferDrawBuffer(inverter_fbo_.id(), inv_attachmts_.at(P(i, j)));
            plane128.draw();
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTextureUnit(0, 0);
    glBindTextureUnit(1, 0);
    glUseProgram(0);
    restore_viewport();
}

void Morpher::draw(const PatchedMesh& mesh, const Texture2D& mixmap) const {
    GLint draw_fbo = 0, read_fbo = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);

    set_viewport(0, 0, width_, height_);
    glBindFramebuffer(GL_FRAMEBUFFER, gbuffer_fbo_.id());

    glBindTextureUnit(3, mixmap.id());
    glBindTextureUnit(4, warp_inverses_->id());
    glBindTextureUnit(5, gauss_colors_->id());
    glBindTextureUnit(6, inverse_CDFs_->id());
    glBindTextureUnit(7, hmrs_->id());
    glBindTextureUnit(8, detail_normals_->id());

    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(renderer_gbuffer_.id());
    renderer_gbuffer_["model"] = mesh.matrix();
    mesh.draw();
    restore_viewport();

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);

    glBindTextureUnit(0, gbuffer_fbo_.depth().id());
    glBindTextureUnit(1, gbuffer_fbo_.color(0).id());
    glBindTextureUnit(2, gbuffer_fbo_.color(1).id());
    glBindTextureUnit(3, gbuffer_fbo_.color(2).id());
    glBindTextureUnit(4, gbuffer_fbo_.color(3).id());
    glBindTextureUnit(5, gbuffer_fbo_.color(4).id());
    glBindTextureUnit(6, gbuffer_fbo_.color(5).id());
    
    glUseProgram(renderer_shading_.id());
    Plane::quad().draw();
    glUseProgram(0);
}

void Morpher::reload_shaders() {
    renderer_gbuffer_.reload();
    renderer_shading_.reload();
    warp_inverter_.reload();
    init_shaders();
}

void Morpher::init_shaders() {
    renderer_gbuffer_["hfs"] = height_factors_;
    renderer_gbuffer_["numMaterials"] = (GLint)num_materials();
    warp_inverter_["resolution"] = glm::vec2((float)inverse_map_size);
}

SharedUniform Morpher::operator[](const std::string& name) {
    bool in_gbuf = renderer_gbuffer_.has_uniform(name);
    bool in_shad = renderer_shading_.has_uniform(name);
    if(in_gbuf && in_shad) {
        return SharedUniform(renderer_gbuffer_[name],
                             renderer_shading_[name]);
    } else if(in_gbuf) {
        return SharedUniform(renderer_gbuffer_[name]);
    } else if(in_shad) {
        return SharedUniform(renderer_shading_[name]);
    }
    ERROR("Unknown uniform " + name);
}

void Morpher::resize(GLsizei width, GLsizei height) {
    width_ = width;
    height_ = height;
    setup_gbuffer();
    std::cout << "Morpher resized to " << width_ << "x" << height_ << std::endl;
}