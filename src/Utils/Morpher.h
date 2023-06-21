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

template<typename T>
using SPtr = std::shared_ptr<T>;

class MorphableMaterial : public Material {
private:
public:
    SPtr<Texture> gcolor;
    SPtr<Texture> invCDF;
    SPtr<Texture> detailNormal;
    float heightFactor;

    MorphableMaterial(Material& mat);
};

class Morpher {
private:
    Material mat1_, mat2_, mat3_;

    Plane plane128_ = Plane(128);
    FBO inverse_w2_12_;
    FBO inverse_w3_13_;
    FBO inverse_w1_21_;
    FBO inverse_w3_23_;
    FBO inverse_w1_31_;
    FBO inverse_w2_32_;
    Program inverse_;

    FBOProgram renderer_;

    void updateInverse(const FBO& inv, SPtr<WarpgridTexture> warpmap, int channel, bool reverse);

public:
    MorphableMaterial morphableMat1;
    MorphableMaterial morphableMat2;
    MorphableMaterial morphableMat3;
    SPtr<WarpgridTexture> warpmap12;
    SPtr<WarpgridTexture> warpmap13;
    SPtr<WarpgridTexture> warpmap23;

    Morpher() = default;
    Morpher(
        const std::string path1,
        const std::string path2,
        const std::string path3,
        const std::string warp12,
        const std::string warp13,
        const std::string warp23);
    void update(SPtr<Texture> mixmap);
    void bindTextures(SPtr<Texture> mixmap) const;
    // SPtr<Texture> inverses() const { return inverse_.texture(); }
    const FBOProgram& renderer() const { return renderer_; }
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