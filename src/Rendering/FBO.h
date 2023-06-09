#pragma once

#include <glad/glad.h>
#include "Texture.h"
#include <memory>

class FBO {
private:
    GLint defaultBuffer_;
    GLuint buffer_;
    std::shared_ptr<Texture> texture_;

    int width_, height_;

public:
    FBO(int width, int height, GLenum internalformat, GLenum format, GLenum type);
    ~FBO();
    void bind() const;
    void unbind() const;
    std::shared_ptr<Texture> texture() const { return texture_; }
};