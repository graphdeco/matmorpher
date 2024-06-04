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
    void attach_color(GLuint index, const SPtr<Texture>& texture);
    void attach_depth(const SPtr<Texture>& texture);
    SPtr<Texture> add_color(GLuint index, GLenum internal_format);
    SPtr<Texture> add_depth(GLenum internal_format);
    Texture& depth() const { return *depth_texture_.value(); }
    Texture& color(GLuint index) const { return *color_textures_.at(index); }
    bool has_color() const { return color_textures_.size() > 0; }
    bool has_depth() const { return depth_texture_.has_value(); }

private:
    GLsizei width_, height_;
    GLuint fbo_id_;
    std::map<GLuint, SPtr<Texture>> color_textures_;
    std::optional<SPtr<Texture>> depth_texture_;

    void assert_size_match(const SPtr<Texture>& texture) const;
};


// class FBO {
// private:
//     GLint defaultBuffer_;
//     GLuint buffer_;
//     std::shared_ptr<Texture> texture_;

//     int width_, height_;

// public:
//     FBO(int width, int height, GLenum internalformat, GLenum format, GLenum type);
//     ~FBO();
//     void bind() const;
//     void unbind() const;
//     std::shared_ptr<Texture> texture() const { return texture_; }
// };

// class FBOProgram : public Program {
// private:
//     FBO fbo_;
// public:
//     FBOProgram(int width, int height, GLenum internalformat, GLenum format, GLenum type)
//     : Program(), fbo_(width, height, internalformat, format, type) {
//     }

//     std::shared_ptr<Texture> texture() const { return fbo_.texture(); }
    
//     void draw(const Mesh& mesh) const {
//         use();
//         fbo_.bind();
//         mesh.draw();
//         fbo_.unbind();
//     }
// };