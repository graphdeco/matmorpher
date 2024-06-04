#pragma once

#include <memory>
#include <string>
#include <filesystem>
#include "Texture.hpp"

namespace fs = std::filesystem;

template<typename T>
using SPtr = std::shared_ptr<T>;

class ColorMap : public Texture8 {
public:
    ColorMap(const fs::path path) : Texture8(path, GL_RGBA, true) {}
};

class NormalMap : public Texture8 {
public:
    NormalMap(const fs::path path) : Texture8(path, GL_RGB, true) {}
};

class HMRMaps : public Texture16 {
public:
    HMRMaps(const fs::path path) : Texture16(path, GL_RGB, true) {}
};


class Material {
public:
    static const fs::path materials_base_path;

    Material(const std::string& name);
    virtual ~Material();
    std::string name() const { return name_; }
    fs::path path() const { return path_; }

    ColorMap& color() const { return *color_; }
    NormalMap& normal() const { return *normal_; }
    HMRMaps& hmr() const { return *hmr_; }

protected:
    const std::string name_;
    const fs::path path_;

    SPtr<ColorMap> color_;
    SPtr<NormalMap> normal_;
    SPtr<HMRMaps> hmr_;
};