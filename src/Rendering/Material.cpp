#include "Material.hpp"
#include <iostream>

const fs::path Material::materials_base_path = fs::path(".\\materials");

Material::Material(const std::string& name)
: name_(name), path_(materials_base_path / name) {
    std::cout << "Loading material " << name_ << " from " << path_ << std::endl;
    color_ = std::make_shared<ColorMap>(path_ / "color.png");
    normal_ = std::make_shared<NormalMap>(path_ / "normal.png");
    hmr_ = std::make_shared<HMRMaps>(path_ / "hmr.png");
}

Material::~Material() {
    std::cout << "Deleted material " << name_ << std::endl;
}
