#include <iostream>
#include <list>
#include <utility>

#include "FBO.hpp"
#include "Utils/Error.hpp"

FBO::FBO(GLsizei width, GLsizei height)
: width_(width), height_(height) {
    glCreateFramebuffers(1, &fbo_id_);
    std::cout << "Created framebuffer " << fbo_id_ << std::endl;
}

FBO::~FBO() {
    glDeleteFramebuffers(1, &fbo_id_);
    std::cout << "Deleted framebuffer " << fbo_id_ << std::endl;
}

void FBO::check() const {
    GLenum status = glCheckNamedFramebufferStatus(fbo_id_, GL_FRAMEBUFFER);
    if(status != GL_FRAMEBUFFER_COMPLETE) {
        ERROR("Framebuffer " + std::to_string(fbo_id_) + " is not complete");
    }
}

void FBO::attach_color(GLuint index, const SPtr<Texture2D>& texture) {
    assert_size_match(texture);
    
    if(index >= GL_MAX_COLOR_ATTACHMENTS) {
        ERROR("Color attachement index out of bounds.");
    }
    glNamedFramebufferTexture(fbo_id_, GL_COLOR_ATTACHMENT0 + index, texture->id(), 0);
    color_textures_[index] = texture;
}

void FBO::attach_color(GLuint index, const SPtr<ArrayTexture2D>& texture, GLint layer) {
    assert_size_match(texture);
    
    if(index >= GL_MAX_COLOR_ATTACHMENTS) {
        ERROR("Color attachement index out of bounds.");
    }
    glNamedFramebufferTextureLayer(fbo_id_, GL_COLOR_ATTACHMENT0 + index, texture->id(), 0, layer);
    color_textures_[index] = texture;
}

void FBO::attach_depth(const SPtr<Texture2D>& texture) {
    assert_size_match(texture);

    switch(texture->internalformat()) {
    case GL_DEPTH_COMPONENT32F:
    case GL_DEPTH_COMPONENT32:
    case GL_DEPTH_COMPONENT24:
    case GL_DEPTH_COMPONENT16:
        break;
    default:
        ERROR("Invalid internal format for depth texture.");
    }

    glNamedFramebufferTexture(fbo_id_, GL_DEPTH_ATTACHMENT, texture->id(), 0);
    depth_texture_ = texture;
}

SPtr<Texture2D> FBO::add_color(GLuint index, GLenum internal_format) {
    auto texture = std::make_shared<Texture2D>(width_, height_, internal_format);
    attach_color(index, texture);
    return texture;
}

SPtr<Texture2D> FBO::add_depth(GLenum internal_format) {
    auto texture = std::make_shared<Texture2D>(width_, height_, internal_format);
    attach_depth(texture);
    return texture;
}

void FBO::resize(GLsizei width, GLsizei height) {
    color_textures_.clear();
    depth_texture_.reset();
    
    width_ = width;
    height_ = height;

    std::cout << "Resized framebuffer " << fbo_id_ << std::endl;
}

void FBO::assert_size_match(const SPtr<Texture2D>& texture) const {
    if(texture->width() != width_ || texture->height() != height_) {
        std::cerr << "Texture size don't match in FBO " << fbo_id_
            << ": (" << texture->width() << ", " <<  texture->height() << "), "
            << "expected (" << width_ << ", " << height_ << ")" << std::endl;
        throw std::runtime_error("Texture sizes don't match.");
    }
}

void FBO::assert_size_match(const SPtr<ArrayTexture2D>& texture) const {
    if(texture->width() != width_ || texture->height() != height_) {
        std::cerr << "Array texture size don't match in FBO " << fbo_id_
            << ": (" << texture->width() << ", " <<  texture->height() << "), "
            << "expected (" << width_ << ", " << height_ << ")" << std::endl;
        throw std::runtime_error("Texture sizes don't match.");
    }
}
