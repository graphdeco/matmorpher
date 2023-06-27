#pragma once

#include <memory>
#include <string>
#include "Texture.h"

class Material {
private:
    const std::string path_;

public:
    std::shared_ptr<Texture> color;
    // std::shared_ptr<Texture> height;
    // std::shared_ptr<Texture> metallic;
    std::shared_ptr<Texture> normal;
    // std::shared_ptr<Texture> roughness;
    std::shared_ptr<Texture> hmr;

    Material(const std::string path);
    std::string path() const { return path_; }
};