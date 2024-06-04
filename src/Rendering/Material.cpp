#include "Material.h"
#include <iostream>

const fs::path Material::materialsBasePath = fs::path(".\\materials");

Material::Material(const std::string name)
: name_(name), path_(materialsBasePath / name) {
    std::cout << "Loading material " << name_ << " from " << path_ << std::endl;
    color = std::make_shared<ColorMap>(path_ / "color.png");
    // height = std::make_shared<HeightMap>(path + "/height.png");
    // metallic = std::make_shared<MetallicMap>(path + "/metallic.png");
    normal = std::make_shared<NormalMap>(path_ / "normal.png");
    // roughness = std::make_shared<RoughnessMap>(path + "/roughness.png");
    hmr = std::make_shared<HeightMetallicRoughnessMaps>(path_ / "hmr.png");
}