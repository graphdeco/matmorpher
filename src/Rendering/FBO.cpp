#include "FBO.h"
#include <iostream>

FBO::~FBO(){
    glDeleteFramebuffers(1, &buffer_);
}

FBO::FBO(int width, int height, GLenum internalformat, GLenum format, GLenum type)
: width_(width), height_(height) {
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &defaultBuffer_);

    glGenFramebuffers(1, &buffer_);
    glBindFramebuffer(GL_FRAMEBUFFER, buffer_);

    texture_ = std::make_shared<Texture>(width, height, internalformat, format, type, (void*)NULL);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_->id(), 0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Frame buffer " << buffer_ << " is not complete" << std::endl;
        throw std::runtime_error("Frame buffer is not complete");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, defaultBuffer_);
}

void FBO::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, buffer_);
    glViewport(0, 0, width_, height_);
}

void FBO::unbind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, defaultBuffer_);
}