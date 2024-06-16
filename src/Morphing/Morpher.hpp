#pragma once

#include <glad/glad.h>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <optional>

#include "Rendering/Texture.hpp"
#include "Rendering/Material.hpp"
#include "Rendering/Program.hpp"
#include "Rendering/Mesh.hpp"
#include "Gaussianize.hpp"
#include "ComputeShader.hpp"
#include "HeightFactor.hpp"
#include "Rendering/FBO.hpp"
#include "Utils/Common.hpp"


/// Represent a morphable material, with extra texture from the original
/// SVBRDF ones.
class MorphableMaterial : public Material {
public:
    /// Loads a morphable material from the material with the given name.
    MorphableMaterial(const std::string& name);

    /// Gaussianzed GL_RGBA32F color (albedo). 
    Texture2D& gauss_color() const { return *gauss_color_; }
    /// Inverse CDF texture of the gaussianized color.
    Texture2D& inverse_CDF() const { return *inverse_CDF_; }
    /// Detail normals extracted from the material's normal and height map.
    Texture2D& detail_normal() const { return *detail_normal_; }
    /// Height factor of the original normal map.
    float height_factor() const { return height_factor_; }

private:
    SPtr<Texture2D> gauss_color_;
    SPtr<Texture2D> inverse_CDF_;
    SPtr<Texture2D> detail_normal_;

    float height_factor_;
};


/// Represents a warpgrid texture, created with the original MatMorpher
/// prototype. The texture is assumed to be a square.
class WarpgridTexture : public Texture2D {
public:
    WarpgridTexture(const fs::path& path);
};


/// Material morphing algorithm engine.
class Morpher {
public:
    /// @brief Instantiate a morphing engine for the given materials.
    /// @param mat_names The names of the materials to load (order matters).
    /// @param width Initial width of the G-buffer texture.
    /// @param height Initial height of the G-buffer texture.
    Morpher(const std::vector<std::string>& mat_names, GLsizei width, GLsizei height);
    /// @brief Updates the internal inverse maps with the given interpolation texture.
    /// @param mixmap The interpolation texture.
    void update(const Texture& mixmap);
    /// @brief Renders the mesh to the framebuffer, with the given interpolation texture.
    /// @param mesh The mesh to render, must supports tesselation.
    /// @param mixmap The interpolation texture to use on the mesh.
    void draw(const PatchedMesh& mesh, const Texture& mixmap) const;
    /// Number of materials being interpolated.
    size_t num_materials() const { return mat_names_.size(); }
    /// The name of the i-th material being interpolated.
    const std::string& material_name(int i) const { return mat_names_.at(i); }
    /// Returns the G-buffer framebuffer.
    const FBO& gbuffer() const { return gbuffer_fbo_; }
    /// Resizes the G-buffer used for rendering.
    void resize(GLsizei width, GLsizei height);

    /// Direct access to the G-buffer renderer uniforms. 
    Uniform& operator[](const std::string& uniform) { return gbuffer_renderer_[uniform]; }

    static const size_t max_num_materials;

private:
    GLsizei width_, height_;

    std::vector<std::string> mat_names_;

    SPtr<ArrayTexture2D> gauss_colors_;
    SPtr<ArrayTexture2D> inverse_CDFs_;
    SPtr<ArrayTexture2D> hmrs_;
    SPtr<ArrayTexture2D> detail_normals_;
    std::vector<float> height_factors_;

    std::map<std::pair<int, int>, WarpgridTexture> warpmaps_;
    SPtr<ArrayTexture2D> warp_inverses_;
    std::map<std::pair<int, int>, GLenum> inv_attachmts_;
    
    Program gbuffer_renderer_, warp_inverter_;
    FBO inverter_fbo_, gbuffer_fbo_;

    /// Setups the G-buffer attachements.
    void setup_gbuffer();
};

