#pragma once

#include <memory>
#include <string>
#include <filesystem>
#include "Texture.hpp"
#include "Utils/Common.hpp"


namespace fs = std::filesystem;


/// Represents the materials with given SVBRDF textures.
/// The textures are loaded from `<materials_base_path>/<name>`
class Material {
public:
    static const fs::path materials_base_path;

    Material(const std::string& name);
    virtual ~Material();
    /// The name of the material
    std::string name() const { return name_; }
    /// The path were the material's SVBRDF textures have been loaded from
    fs::path path() const { return path_; }
    /// The 8 bit RGBA color (albedo) texture
    Texture2D& color() const { return *color_; }
    /// The 8 bit RGB (xyz) normal map
    Texture2D& normal() const { return *normal_; }
    /// Combined 16 bit height map (red channel), metallicness map
    /// (green channel) and roughness map (blue channel)
    Texture2D& hmr() const { return *hmr_; }

protected:
    const std::string name_;
    const fs::path path_;

    SPtr<Texture2D> color_;
    SPtr<Texture2D> normal_;
    SPtr<Texture2D> hmr_;
};