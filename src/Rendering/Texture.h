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
    int width_, height_;
public:
    Texture();
    Texture(int width, int height, GLenum internalformat);
    Texture(int width, int height, GLenum internalformat, GLenum format, GLenum type, void* data);
    virtual ~Texture();

    GLuint id() const { return id_; }
    int width() const { return width_; }
    int height() const { return height_; }
};

class Texture8 : public Texture {
protected:
    int nrChannels_;
public:
    Texture8(const fs::path path, GLenum internalformat, GLenum format, GLenum type, bool flip=false);
};

class Texture16 : public Texture {
protected:
    int nrChannels_;
public:
    Texture16(const fs::path path, GLenum internalformat, GLenum format, GLenum type, bool flip=false);
};


class ColorMap : public Texture8 {
public:
    ColorMap(const fs::path path)
    : Texture8(path, GL_RGBA8, GL_RGB, GL_UNSIGNED_BYTE, true) {}
};

class HeightMap : public Texture16 {
public:
    HeightMap(const fs::path path)
    : Texture16(path, GL_R16, GL_RED, GL_UNSIGNED_SHORT, true) {}
};

class MetallicMap : public Texture8 {
public:
    MetallicMap(const fs::path path)
    : Texture8(path, GL_R8, GL_RED, GL_UNSIGNED_BYTE, true) {}
};

class NormalMap : public Texture8 {
public:
    NormalMap(const fs::path path)
    : Texture8(path, GL_RGBA8, GL_RGB, GL_UNSIGNED_BYTE, true) {}
};

class RoughnessMap : public Texture8 {
public:
    RoughnessMap(const fs::path path)
    : Texture8(path, GL_R8, GL_RED, GL_UNSIGNED_BYTE, true) {}
};

class HeightMetallicRoughnessMaps : public Texture16 {
public:
    HeightMetallicRoughnessMaps(const fs::path path)
    : Texture16(path, GL_RGB16, GL_RGB, GL_UNSIGNED_SHORT, true) {}
};

class WarpgridTexture : public Texture {
public:
    WarpgridTexture(const fs::path path);
};