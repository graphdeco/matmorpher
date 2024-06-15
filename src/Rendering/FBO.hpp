#pragma once

#include <glad/glad.h>
#include <memory>

#include "Texture.hpp"
#include "Program.hpp"
#include "Mesh.hpp"
#include "Utils/Common.hpp"


/// Represents an OpenGL framebuffer and its attached textures.
class FBO
{
public:
    /// Creates framebuffer, with a name as a label (for debug).
    FBO(const std::string& name);
    ~FBO();
    /// OpenGL object id.
    GLuint id() const { return fbo_id_; }
    /// Check if the framebuffer is complete.
    void check() const;
    /// Attach a texture to the specified color attachment index.
    void attach_color(GLuint index, const SPtr<Texture2D>& texture);
    /// Attach a layer of an array texture to the specified color
    /// attachement index.
    void attach_color(GLuint index, const SPtr<ArrayTexture2D>& texture, GLint layer);
    /// Attach a depth texture to the depth attachement of the
    /// framebuffer.
    void attach_depth(const SPtr<Texture2D>& texture);
    /// Creates a texture of the given format and size and attach it
    /// to the specified color attachement index.
    SPtr<Texture2D> add_color(
        GLuint index, GLsizei width, GLsizei height, GLenum internal_format);
    /// Creates a depth texture of the given format and size and attach
    /// it to the specified depth attachement of the framebuffer.
    SPtr<Texture2D> add_depth(
        GLsizei width, GLsizei height, GLenum internal_format);
    /// Returns the depth texture attached to the depth attachement
    /// of this frambuffer.
    Texture2D& depth() const { return *depth_texture_.value(); }
    /// Returns the texture attached to the color attachement with the
    /// given index.
    Texture& color(GLuint index) const { return *color_textures_.at(index); }
    /// `true` if the framebuffer has at least one color attachement.
    bool has_color() const { return color_textures_.size() > 0; }
    /// `true` if the framebuffer has a depth attachement.
    bool has_depth() const { return depth_texture_.has_value(); }

private:
    GLuint fbo_id_;

    std::map<GLuint, SPtr<Texture>> color_textures_;
    std::optional<SPtr<Texture2D>> depth_texture_;

    std::string name_;
};
