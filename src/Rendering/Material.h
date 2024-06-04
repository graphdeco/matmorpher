#pragma once

#include <memory>
#include <string>
#include <filesystem>
#include "Texture.h"

namespace fs = std::filesystem;

class Material {
protected:
    const std::string name_;
    const fs::path path_;

public:
    static const fs::path materialsBasePath;

    std::shared_ptr<Texture> color;
    // std::shared_ptr<Texture> height;
    // std::shared_ptr<Texture> metallic;
    std::shared_ptr<Texture> normal;
    // std::shared_ptr<Texture> roughness;
    std::shared_ptr<Texture> hmr;

    Material(const std::string name);
    std::string name() const { return name_; }
    fs::path path() const { return path_; }
};