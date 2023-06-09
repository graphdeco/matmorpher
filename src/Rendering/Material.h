#pragma once

#include <memory>
#include <string>
#include "Texture.h"
#include "Utils/Gaussianize.h"

class Material {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

public:
    const std::string path;

    SPtr<Texture> color;
    SPtr<Texture> gcolor;
    SPtr<Texture> height;
    SPtr<Texture> metallic;
    SPtr<Texture> normal;
    SPtr<Texture> roughness;

    Material() = default;
    // Material(int width, int height);
    Material(const std::string path);
};