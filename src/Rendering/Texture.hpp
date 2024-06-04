#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <optional>
#include <filesystem>

namespace fs = std::filesystem;

class Texture {
protected:
    GLuint id_;
    GLenum target_;

    Texture(GLenum target);
    virtual ~Texture();

public:
    GLenum target() const { return target_; }
};

class Texture2D : public Texture {
protected:
    GLsizei width_, height_;
    GLenum internalformat_;

    Texture2D();

public:
    Texture2D(GLsizei width, GLsizei height, GLenum internalformat);
    Texture2D(GLsizei width, GLsizei height, GLenum internalformat, void* data, GLenum format, GLenum type);

    GLuint id() const { return id_; }
    GLsizei width() const { return width_; }
    GLsizei height() const { return height_; }
    GLenum internalformat() const { return internalformat_; }
};

class Texture8 : public Texture2D {
protected:
    int nr_channels_;
public:
    Texture8(const fs::path path, GLenum format, bool flip=false);
};

class Texture16 : public Texture2D {
protected:
    int nr_channels_;
public:
    Texture16(const fs::path path, GLenum format, bool flip=false);
};
