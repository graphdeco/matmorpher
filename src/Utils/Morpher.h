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

class Morpher {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

    Material morphed_;

    SPtr<FBO> gaussFBO_;
    SPtr<FBO> colorFBO_;
    SPtr<FBO> metallicFBO_;
    SPtr<FBO> roughnessFBO_;
    SPtr<FBO> heightFBO_;
    SPtr<FBO> normalFBO_;
    Program gaussMixer_;
    Program colorRevert_;
    Program metallicMixer_;
    Program roughnessMixer_;
    Program heightMixer_;
    Program normalMixer_;

    Plane plane_ = Plane(128);

    float hf1_, hf2_;

public:
    Material mat1;
    Material mat2;

    SPtr<WarpgridTexture> warpmap;

    SPtr<Texture> invCDF1;
    SPtr<Texture> invCDF2;

    Morpher() = default;
    Morpher(const std::string path1, const std::string path2, const std::string warppath);
    void gaussianize();
    void computeHeightFactors();
    const Material& morphed(GLuint mixTexture);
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