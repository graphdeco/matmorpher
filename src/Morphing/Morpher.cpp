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


MorphableMaterial::MorphableMaterial(const std::string& name)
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
    height_factor_ = compute_height_factor(*normal_, *hmr_);
    stop_recording();
    std::cout << "Height factor: " << height_factor_ << " (" << duration << " ms)" << std::endl;

    std::cout << "Computing normal details for " << name_ << std::endl;
    start_recording();
    detail_normal_ = get_normal_details(*normal_, *hmr_, height_factor_);
    stop_recording();
    std::cout << "Normal details: " << duration << " ms" << std::endl;
}


WarpgridTexture::WarpgridTexture(const fs::path& path)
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


static std::pair<int, int> P(int i, int j) { return std::make_pair(i, j); };

Morpher::Morpher(const std::vector<std::string>& mat_names, GLsizei width, GLsizei height)
: width_(width), height_(height),
    mat_names_(mat_names),
    gbuffer_renderer_({
        Shader::vert("../src/Shaders/matmorpher.vert"),
        Shader::tesc("../src/Shaders/matmorpher.tesc"),
        Shader::tese("../src/Shaders/matmorpher.tese"),
        Shader::frag("../src/Shaders/matmorpher.frag")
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

    std::vector<MorphableMaterial> mats;
    for(const std::string& name : mat_names){
        mats.emplace_back(name);
    }

    auto array_tex_from = [&mats, this](const Texture2D& tex) {
        return std::make_shared<ArrayTexture2D>(
            tex.width(), tex.height(),
            (GLsizei)num_materials(), tex.internal_format()
        );
    };
    const auto& ref_mat = mats.at(0);
    gauss_colors_   = array_tex_from(ref_mat.gauss_color());
    inverse_CDFs_   = array_tex_from(ref_mat.inverse_CDF());
    hmrs_           = array_tex_from(ref_mat.hmr());
    detail_normals_ = array_tex_from(ref_mat.gauss_color());
    gauss_colors_   = array_tex_from(ref_mat.detail_normal());
    
    height_factors_.reserve(num_materials());

    for(int i = 0; i < num_materials(); i++) {
        const auto& mat = mats.at(i);
        gauss_colors_->copy(  mat.gauss_color(),   i);
        inverse_CDFs_->copy(  mat.inverse_CDF(),   i);
        hmrs_->copy(          mat.hmr(),           i);
        detail_normals_->copy(mat.detail_normal(), i);

        height_factors_.push_back(mat.height_factor());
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
    
    auto& gbuf_init = *gbuffer_renderer_.reload_callback([this](){
        gbuffer_renderer_["hfs"] = height_factors_;
        gbuffer_renderer_["numMaterials"] = (GLint)num_materials();
    });
    gbuf_init();

    auto& invert_init = *warp_inverter_.reload_callback([this](){
        warp_inverter_["resolution"] = glm::vec2((float)inverse_map_size);
    });
    invert_init();
}

void Morpher::setup_gbuffer() {
    gbuffer_fbo_.add_color(0, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(1, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(2, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(3, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(4, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(5, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(6, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_color(7, width_, height_, GL_RGBA32F);
    gbuffer_fbo_.add_depth(width_, height_, GL_DEPTH_COMPONENT32F);

    for(int i = 0; i <= 5; i++) {
        GLuint tex = gbuffer_fbo_.color(i).id();
        glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTextureParameteri(tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
    }
    glTextureParameteri(gbuffer_fbo_.depth().id(), GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(gbuffer_fbo_.depth().id(), GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(gbuffer_fbo_.depth().id(), GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(gbuffer_fbo_.depth().id(), GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
    
    static const GLenum bufs[] = {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1,
        GL_COLOR_ATTACHMENT2,
        GL_COLOR_ATTACHMENT3,
        GL_COLOR_ATTACHMENT4,
        GL_COLOR_ATTACHMENT5,
        GL_COLOR_ATTACHMENT6,
        GL_COLOR_ATTACHMENT7
    };
    glNamedFramebufferDrawBuffers(gbuffer_fbo_.id(), 8, bufs);
}

void Morpher::update(const Texture& mixmap) {
    static Plane plane128(128);

    Viewport vp;
    glGetIntegerv(GL_VIEWPORT, (GLint*)&vp);
    glViewport(0, 0, inverse_map_size, inverse_map_size);
    glBindTextureUnit(0, mixmap.id());
    glBindFramebuffer(GL_FRAMEBUFFER, inverter_fbo_.id());
    warp_inverter_.use();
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
    glViewport(vp.x, vp.y, vp.width, vp.height);
}

void Morpher::draw(const PatchedMesh& mesh, const Texture& mixmap) const {
    glEnable(GL_DEPTH_TEST);

    GLint draw_fbo = 0, read_fbo = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);

    Viewport vp;
    glGetIntegerv(GL_VIEWPORT, (GLint*)&vp);

    glBindFramebuffer(GL_FRAMEBUFFER, gbuffer_fbo_.id());
    glViewport(0, 0, width_, height_);

    glBindTextureUnit(3, mixmap.id());
    glBindTextureUnit(4, warp_inverses_->id());
    glBindTextureUnit(5, gauss_colors_->id());
    glBindTextureUnit(6, inverse_CDFs_->id());
    glBindTextureUnit(7, hmrs_->id());
    glBindTextureUnit(8, detail_normals_->id());

    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    gbuffer_renderer_.use();
    gbuffer_renderer_["model"] = mesh.matrix();
    mesh.draw();
    
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);
    glViewport(vp.x, vp.y, vp.width, vp.height);
}

void Morpher::resize(GLsizei width, GLsizei height) {
    width_ = width;
    height_ = height;
    setup_gbuffer();
    std::cout << "Morpher resized to " << width_ << "x" << height_ << std::endl;
}