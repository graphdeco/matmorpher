#pragma once

#include <glad/glad.h>
#include <memory>
#include <vector>
#include <string>
#include <map>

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
    Texture& gcolor() const { return *gcolor_; }
    Texture& invCDF() const { return *invCDF_; }
    Texture& detail_normal() const { return *detail_normal_; }
    float height_factor() const { return height_factor_; }

private:
    SPtr<Texture> gcolor_;
    SPtr<Texture> invCDF_;
    SPtr<Texture> detail_normal_;
    float height_factor_;
};


class WarpgridTexture : public Texture {
public:
    WarpgridTexture(const fs::path path);
};


class Morpher {
public:
    Morpher(const std::vector<std::string>& mat_names);
    void update(const Texture& mixmap);
    void draw(const PatchedMesh& mesh, const Texture& mixmap) const;
    size_t num_materials() const { return materials_.size(); }
    MorphableMaterial& material(int i) { return materials_[i]; }

    Uniform& operator[](const std::string& name) { return renderer_[name]; }

    void reload_shaders();

private:
    std::vector<MorphableMaterial> materials_;
    Program renderer_;
    Plane plane128_;
    std::map<Pair, SPtr<FBO>> warp_inverses_;
    Program warp_inverter_;
    std::map<Pair, WarpgridTexture> warpmaps_;

    void init_shaders();
};


// class Morpher {
// private:
//     template<typename T>
//     using SPtr = std::shared_ptr<T>;

//     Material morphed_;

//     ComputeShader colorCompute_;

// public:
//     Material mat1;
//     Material mat2;

//     SPtr<WarpgridTexture> warpmap;

//     SPtr<Texture> invCDF1;
//     SPtr<Texture> invCDF2;

//     Morpher() = default;
//     Morpher(const std::string path1, const std::string path2, const std::string warppath);
//     void gaussianize();
//     void computeHeightFactors();
//     const Material& morphed(GLuint mixTexture);
//     void reloadShaders();
// };