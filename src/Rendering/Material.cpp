#include "Material.hpp"
#include <iostream>

const fs::path Material::materials_base_path = fs::path("./materials");

Material::Material(const std::string& name)
: name_(name), path_(materials_base_path / name) {
    std::cout << "Loading material " << name_ << " from " << path_ << std::endl;
    color_ = std::make_shared<Texture8>(path_ / "color.png", GL_RGBA, true);
    normal_ = std::make_shared<Texture8>(path_ / "normal.png", GL_RGB, true);
    hmr_ = std::make_shared<Texture16>(path_ / "hmr.png", GL_RGB, true);
}

Material::~Material() {
    std::cout << "Deleted material " << name_ << std::endl;
}
