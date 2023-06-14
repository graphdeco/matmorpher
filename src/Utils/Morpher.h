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
    Plane plane128_ = Plane(128);
    FBOProgram displace_;
    FBOProgram renderer_;

    Material mat1_, mat2_;

public:
    MorphableMaterial morphableMat1;
    MorphableMaterial morphableMat2;
    SPtr<WarpgridTexture> warpmap;

    Morpher() = default;
    Morpher(const std::string path1, const std::string path2, const std::string warppath);
    void update(SPtr<Texture> mixmap);
    void bindTextures(SPtr<Texture> mixmap) const;
    SPtr<Texture> displacement() const { return displace_.texture(); }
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