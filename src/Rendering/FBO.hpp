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
    FBO(const std::string& name);
    ~FBO();
    GLuint id() const { return fbo_id_; }
    void check() const;
    void attach_color(GLuint index, const SPtr<Texture2D>& texture);
    void attach_color(GLuint index, const SPtr<ArrayTexture2D>& texture, GLint layer);
    void attach_depth(const SPtr<Texture2D>& texture);
    SPtr<Texture2D> add_color(GLuint index, GLsizei width, GLsizei height, GLenum internal_format);
    SPtr<Texture2D> add_depth(GLsizei width, GLsizei height, GLenum internal_format);
    Texture2D& depth() const { return *depth_texture_.value(); }
    Texture& color(GLuint index) const { return *color_textures_.at(index); }
    bool has_color() const { return color_textures_.size() > 0; }
    bool has_depth() const { return depth_texture_.has_value(); }

private:
    GLuint fbo_id_;
    std::string name_;
    std::map<GLuint, SPtr<Texture>> color_textures_;
    std::optional<SPtr<Texture2D>> depth_texture_;
};
