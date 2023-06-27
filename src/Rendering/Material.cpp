#include "Material.h"
#include <iostream>

Material::Material(const std::string path)
: path_(path) {
    std::cout << "Loading material " << path << std::endl;
    color = std::make_shared<ColorMap>(path + "/color.png");
    // height = std::make_shared<HeightMap>(path + "/height.png");
    // metallic = std::make_shared<MetallicMap>(path + "/metallic.png");
    normal = std::make_shared<NormalMap>(path + "/normal.png");
    // roughness = std::make_shared<RoughnessMap>(path + "/roughness.png");
    hmr = std::make_shared<HeightMetallicRoughnessMaps>(path + "/hmr.png");
}