#pragma once

#include <glad/glad.h>
#include "Texture.h"
#include "Program.h"
#include "Mesh.h"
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

class FBOProgram : public Program {
private:
    FBO fbo_;
public:
    FBOProgram(int width, int height, GLenum internalformat, GLenum format, GLenum type)
    : Program(), fbo_(width, height, internalformat, format, type) {
    }

    std::shared_ptr<Texture> texture() const { return fbo_.texture(); }
    
    void draw(const Mesh& mesh) const {
        use();
        fbo_.bind();
        mesh.draw();
        fbo_.unbind();
    }
};