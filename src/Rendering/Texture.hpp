#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <optional>
#include <filesystem>
#include <functional>

#include "Maths/Utils.hpp"

namespace fs = std::filesystem;

/// Generic OpenGL texture wrapper, created on construction, freed on destruction
class Texture {
public:
    virtual ~Texture();

    /// OpenGL texture id
    GLuint id() const { return id_; }
    /// OpenGL texture target
    GLenum target() const { return target_; }
    /// OpenGL internal format
    virtual GLenum internal_format() const = 0;
    /// Width (x) of the texture
    virtual GLsizei width() const = 0;
    /// Height (y) of the texture
    virtual GLsizei height() const = 0;
    /// Depth (z) of the texture
    virtual GLsizei depth() const = 0;
    /// True if the texture dimensions are powers of two
    virtual bool is_size_pow2() const = 0;

protected:
    GLuint id_;
    GLenum target_;

    Texture(GLenum target);
};

class Texture2D : public Texture {
public:
    Texture2D(GLsizei width, GLsizei height, GLenum internal_format);

    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    GLsizei depth() const override { return 1; }
    GLenum internal_format() const override { return internal_format_; }
    bool is_size_pow2() const override { return is_pow2(width_) && is_pow2(height_); };

protected:
    GLsizei width_, height_;
    GLenum internal_format_;

    Texture2D();
};

class Texture8 : public Texture2D {
public:
    Texture8(const fs::path& path, GLenum format, bool flip=false);
protected:
    int nr_channels_;
};

class Texture16 : public Texture2D {
public:
    Texture16(const fs::path& path, GLenum format, bool flip=false);
protected:
    int nr_channels_;
};

class ArrayTexture2D : public Texture
{
public:
    ArrayTexture2D(GLsizei width, GLsizei height, GLsizei layers, GLenum internal_format);
    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    /// Alias for the number of layers, in that case
    GLsizei depth() const override { return layers_; }
    /// Number of layers in the array texture
    GLsizei layers() const { return layers_; }
    GLenum internal_format() const override { return internal_format_; }
    /// @brief Copies a 2D texture into the designated layer, if size and
    /// types are compatibles
    void copy(const Texture2D& src_tex, GLuint dest_layer);
    bool is_size_pow2() const override { return is_pow2(width_) && is_pow2(height_); };

private:
    GLsizei width_, height_, layers_;
    GLenum internal_format_;
};

class Texture3D : public Texture {
public:
    Texture3D(GLsizei width, GLsizei height, GLsizei depth, GLenum internal_format);

    GLsizei width() const override { return width_; }
    GLsizei height() const override { return height_; }
    GLsizei depth() const override { return depth_; }
    GLenum internal_format() const override { return internal_format_; }
    bool is_size_pow2() const override {
        return is_pow2(width_) && is_pow2(height_) && is_pow2(depth_);
    }

protected:
    GLsizei width_, height_, depth_;
    GLenum internal_format_;
};


class Program;

class Cubemap : public Texture
{
public:
    Cubemap(GLsizei resolution, GLenum internalformat);
    GLenum internal_format() const override { return internal_format_; }
    GLsizei width() const override { return resolution_; }
    GLsizei height() const override { return resolution_; }
    GLsizei depth() const override { return resolution_; }
    bool is_size_pow2() const override { return true; }
    void foreach_face(const std::function<void(int, const glm::mat4&)>& fn);
    // void initialize_faces();
    // void update_faces(Program& face_renderer);
    // void finalize_faces();

protected:
    GLsizei resolution_;
    GLenum internal_format_;
};

class HDRCubemap : public Cubemap
{
public:
    HDRCubemap(const fs::path& path);
private:
};