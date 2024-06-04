#pragma once

#include <glad/glad.h>
#include <memory>
#include "Rendering/Texture.h"
#include "Rendering/Material.h"
#include "Rendering/Program.h"
#include "Rendering/Mesh.h"
#include "Gaussianize.h"
#include "ComputeShader.h"
#include "HeightFactor.h"
#include "Rendering/FBO.h"
#include <vector>
#include <string>
#include <map>

template<typename T>
using SPtr = std::shared_ptr<T>;

using Pair = std::pair<int, int>;

class MorphableMaterial : public Material {
private:
public:
    SPtr<Texture> gcolor;
    SPtr<Texture> invCDF;
    SPtr<Texture> detailNormal;
    float heightFactor;

    MorphableMaterial(const std::string name);
};

class Morpher {
private:
    std::vector<MorphableMaterial> mats_;

    Plane plane128_ = Plane(128);
    std::map<Pair, SPtr<FBO>> warpInverses_;
    Program inverse_;

    FBOProgram renderer_;

    void updateInverse(SPtr<FBO> inv, SPtr<WarpgridTexture> warpmap, int channel, bool reverse);

public:
    std::map<Pair, SPtr<WarpgridTexture>> warpmaps;

    Morpher(const std::vector<std::string>& matNames);
    void update(SPtr<Texture> mixmap);
    void bindTextures(SPtr<Texture> mixmap) const;
    int numMaterials() const { return mats_.size(); }
    const FBOProgram& renderer() const { return renderer_; }
    const MorphableMaterial& material(int i) { return mats_[i]; }
    void reloadShaders();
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