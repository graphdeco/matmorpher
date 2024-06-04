#pragma once

#include <glad/glad.h>
#include <memory>

#include "Texture.hpp"
#include "Program.hpp"
#include "Mesh.hpp"

template<typename T>
using SPtr = std::shared_ptr<T>;


class FBO
{
public:
    FBO(GLsizei width, GLsizei height);
    ~FBO();
    GLuint id() const { return fbo_id_; }
    GLsizei width() const { return width_; }
    GLsizei height() const { return height_; }
    void check() const;
    void attach_color(GLuint index, const SPtr<Texture2D>& texture);
    void attach_color(GLuint index, const SPtr<ArrayTexture2D>& texture, GLint layer);
    void attach_depth(const SPtr<Texture2D>& texture);
    SPtr<Texture2D> add_color(GLuint index, GLenum internal_format);
    SPtr<Texture2D> add_depth(GLenum internal_format);
    Texture2D& depth() const { return *depth_texture_.value(); }
    Texture& color(GLuint index) const { return *color_textures_.at(index); }
    bool has_color() const { return color_textures_.size() > 0; }
    bool has_depth() const { return depth_texture_.has_value(); }
    void resize(GLsizei width, GLsizei height);

private:
    GLsizei width_, height_;
    GLuint fbo_id_;
    std::map<GLuint, SPtr<Texture>> color_textures_;
    std::optional<SPtr<Texture2D>> depth_texture_;

    void assert_size_match(const SPtr<Texture2D>& texture) const;
    void assert_size_match(const SPtr<ArrayTexture2D>& texture) const;
};
