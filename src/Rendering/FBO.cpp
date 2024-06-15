#include <iostream>
#include <list>
#include <utility>

#include "FBO.hpp"
#include "Utils/Common.hpp"

FBO::FBO(const std::string& name) : name_(name) {
    glCreateFramebuffers(1, &fbo_id_);
    std::cout << "Created framebuffer " << fbo_id_ << " (" << name_ << ") " << std::endl;
}

FBO::~FBO() {
    glDeleteFramebuffers(1, &fbo_id_);
    std::cout << "Deleted framebuffer " << fbo_id_ << " (" << name_ << ") " << std::endl;
}

void FBO::check() const {
    GLenum status = glCheckNamedFramebufferStatus(fbo_id_, GL_FRAMEBUFFER);
    if(status != GL_FRAMEBUFFER_COMPLETE) {
        ERROR("Framebuffer " + std::to_string(fbo_id_) + " is not complete");
    }
}

void FBO::attach_color(GLuint index, const SPtr<Texture2D>& texture) {
    if(index >= GL_MAX_COLOR_ATTACHMENTS) {
        ERROR("Color attachement index out of bounds.");
    }
    GLenum attachement = GL_COLOR_ATTACHMENT0 + index;
    glNamedFramebufferTexture(fbo_id_, attachement, texture->id(), 0);
    color_textures_[index] = texture;
}

void FBO::attach_color(GLuint index, const SPtr<ArrayTexture2D>& texture, GLint layer) {
    if(index >= GL_MAX_COLOR_ATTACHMENTS) {
        ERROR("Color attachement index out of bounds.");
    }
    GLenum attachement = GL_COLOR_ATTACHMENT0 + index;
    glNamedFramebufferTextureLayer(fbo_id_, attachement, texture->id(), 0, layer);
    color_textures_[index] = texture;
}

void FBO::attach_depth(const SPtr<Texture2D>& texture) {
    switch(texture->internal_format()) {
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

SPtr<Texture2D> FBO::add_color(GLuint index, GLsizei width, GLsizei height, GLenum internal_format) {
    auto texture = std::make_shared<Texture2D>(width, height, internal_format);
    attach_color(index, texture);
    return texture;
}

SPtr<Texture2D> FBO::add_depth(GLsizei width, GLsizei height, GLenum internal_format) {
    auto texture = std::make_shared<Texture2D>(width, height, internal_format);
    attach_depth(texture);
    return texture;
}
