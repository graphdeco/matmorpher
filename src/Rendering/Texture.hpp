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
    virtual GLsizei width() const = 0;
    virtual GLsizei height() const = 0;
    virtual GLsizei depth() const = 0;

public:
    GLuint id() const { return id_; }
    GLenum target() const { return target_; }
    virtual GLenum internalformat() const = 0;
};

class Texture2D : public Texture {
protected:
    GLsizei width_, height_;
    GLenum internalformat_;

    Texture2D();

public:
    Texture2D(GLsizei width, GLsizei height, GLenum internalformat);

    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    GLsizei depth() const override { return 1; }
    GLenum internalformat() const override { return internalformat_; }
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

class ArrayTexture2D : public Texture
{
public:
    ArrayTexture2D(GLsizei width, GLsizei height, GLsizei layers, GLenum internalformat);
    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    GLsizei depth() const override { return layers_; }
    GLsizei layers() const { return layers_; }
    GLenum internalformat() const override { return internalformat_; }
    void copy(const Texture2D& src_tex, GLuint dest_layer);

private:
    GLsizei width_, height_, layers_;
    GLenum internalformat_;
};

class Texture3D : public Texture {
protected:
    GLsizei width_, height_, depth_;
    GLenum internalformat_;

    Texture3D();

public:
    Texture3D(GLsizei width, GLsizei height, GLsizei depth, GLenum internalformat);

    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    GLsizei depth() const override { return depth_; }
    GLenum internalformat() const override { return internalformat_; }
};