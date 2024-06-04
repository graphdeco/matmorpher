#pragma once

#include <glad/glad.h>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <optional>

#include "Rendering/Texture.hpp"
#include "Rendering/Material.hpp"
#include "Rendering/Program.hpp"
#include "Rendering/Mesh.hpp"
#include "Gaussianize.hpp"
#include "ComputeShader.hpp"
#include "HeightFactor.hpp"
#include "Rendering/FBO.hpp"

template<typename T>
using SPtr = std::shared_ptr<T>;

using Pair = std::pair<int, int>;


class MorphableMaterial : public Material {
public:
    MorphableMaterial(const std::string name);
    Texture2D& gcolor() const { return *gcolor_; }
    Texture2D& invCDF() const { return *invCDF_; }
    Texture2D& detail_normal() const { return *detail_normal_; }
    float height_factor() const { return height_factor_; }

private:
    SPtr<Texture2D> gcolor_;
    SPtr<Texture2D> invCDF_;
    SPtr<Texture2D> detail_normal_;
    float height_factor_;
};


class WarpgridTexture : public Texture2D {
public:
    WarpgridTexture(const fs::path path);
};


class SharedUniform
{
public:
    SharedUniform(Uniform& u1, Uniform& u2);
    SharedUniform(Uniform& u1);

    template<typename T>
    SharedUniform& operator=(T&& value) {
        (*u1_) = value;
        if(u2_.has_value()) {
            (*u2_.value()) = value;
        }
        return *this;
    }

private:
    Uniform* u1_;
    std::optional<Uniform*> u2_;
};


class Morpher {
public:
    Morpher(const std::vector<std::string>& mat_names, GLsizei width, GLsizei height);
    void update(const Texture2D& mixmap);
    void draw(const PatchedMesh& mesh, const Texture2D& mixmap) const;
    size_t num_materials() const { return mat_names_.size(); }
    const std::string& material(int i) const { return mat_names_.at(i); }
    void resize(GLsizei width, GLsizei height);

    SharedUniform operator[](const std::string& name);

    void reload_shaders();

    static const size_t max_num_materials;

private:
    GLsizei width_, height_;

    std::vector<std::string> mat_names_;

    SPtr<ArrayTexture2D> gauss_colors_;
    SPtr<ArrayTexture2D> invCDFs_;
    SPtr<ArrayTexture2D> hmrs_;
    SPtr<ArrayTexture2D> detail_normals_;
    std::vector<float> height_factors_;

    Program renderer_gbuffer_;
    Program renderer_shading_;
    FBO gbuffer_fbo_;

    Plane plane128_;
    FBO inverter_fbo_;
    SPtr<ArrayTexture2D> warp_inverses_;
    std::map<Pair, GLenum> inverse_attach_;
    Program warp_inverter_;

    std::map<Pair, WarpgridTexture> warpmaps_;

    void init_shaders();
};

