#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <exception>
#include <fstream>
#include <vector>
#include <filesystem>
#include <initializer_list>

#include "Texture.hpp"
#include "Utils/Common.hpp"


Texture::Texture(GLenum target) : target_(target) {
    glCreateTextures(target_, 1, &id_);
    std::cout << "Created texture " << id_ << std::endl;
}

Texture::~Texture() {
    glDeleteTextures(1, &id_);
    std::cout << "Deleted texture " << id_ << std::endl;
}


Texture2D::Texture2D() : Texture(GL_TEXTURE_2D) {
    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

Texture2D::Texture2D(GLsizei width, GLsizei height, GLenum internalformat)
: Texture(GL_TEXTURE_2D), width_(width), height_(height), internal_format_(internalformat) {
    glTextureStorage2D(id_, 1, internal_format_, width_, height_);
}


static GLenum channels_to_format(int nr_channels) {
    switch(nr_channels) {
    case 1: return GL_RED;
    case 2: return GL_RG;
    case 3: return GL_RGB;
    case 4: return GL_RGBA;
    default:
        ERROR("Invalid number of channels");
    }
}

static int format_to_channels(GLenum format) {
    switch(format) {
    case GL_RED: return 1;
    case GL_RG: return 2;
    case GL_RGB: return 3;
    case GL_RGBA: return 4;
    default:
        ERROR("Invalid image format");
    }
}

static bool is_format_compatible(GLenum format_from, GLenum format_to) {
    int channels_from = format_to_channels(format_from);
    int channels_to = format_to_channels(format_to);
    return channels_from <= channels_to;
}

Texture8::Texture8(const fs::path& path, GLenum format, bool flip)
: Texture2D() {
    if(!std::filesystem::exists(path)){
        ERROR("Couldn't find texture " + path.string());
    }

    stbi_set_flip_vertically_on_load(flip);
    unsigned char* data = stbi_load(path.string().c_str(), &width_, &height_, &nr_channels_, 0);
    
    if (data){
        GLenum image_format = channels_to_format(nr_channels_);
        if(!is_format_compatible(image_format, format)) {
            ERROR("Image format of " + path.string() + " incompatible with expected format");
        }

        internal_format_ = [&format](){
            switch(format){
            case GL_RED: return GL_R8;
            case GL_RG: return GL_RG8;
            case GL_RGB: return GL_RGB8;
            case GL_RGBA: return GL_RGBA8;
            default:
                ERROR("Invalid image format");
            }
        }();

        glBindTexture(GL_TEXTURE_2D, id_);
        glTexImage2D(GL_TEXTURE_2D, 0, internal_format_, width_, height_, 0, image_format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        std::cout << "Loaded 8 bit image " << path << std::endl;

    } else {
        ERROR("Failed to load image");
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}

Texture16::Texture16(const fs::path& path, GLenum format, bool flip)
: Texture2D() {
    if(!std::filesystem::exists(path)){
        ERROR("Couldn't find texture " + path.string());
    }

    stbi_set_flip_vertically_on_load(flip);
    unsigned short* data = stbi_load_16(path.string().c_str(), &width_, &height_, &nr_channels_, 0);
    
    if (data){
        GLenum image_format = channels_to_format(nr_channels_);
        if(!is_format_compatible(image_format, format)) {
            ERROR("Image format of " + path.string() + " incompatible with expected format");
        }

        internal_format_ = [&format](){
            switch(format){
            case GL_RED: return GL_R16;
            case GL_RG: return GL_RG16;
            case GL_RGB: return GL_RGB16;
            case GL_RGBA: return GL_RGBA16;
            default:
                ERROR("Invalid image format");
            }
        }();
        
        glBindTexture(GL_TEXTURE_2D, id_);
        glTexImage2D(GL_TEXTURE_2D, 0, internal_format_, width_, height_, 0, image_format, GL_UNSIGNED_SHORT, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        std::cout << "Loaded 16 bit image " << path << std::endl;

    } else {
        ERROR("Failed to load image");
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}


ArrayTexture2D::ArrayTexture2D(GLsizei width, GLsizei height, GLsizei layers, GLenum internalformat)
: Texture(GL_TEXTURE_2D_ARRAY),
    width_(width),
    height_(height),
    layers_(layers),
    internal_format_(internalformat)
{
    glTextureStorage3D(id_, 1, internal_format_, width_, height_, layers_);
}

void ArrayTexture2D::copy(const Texture2D& src_tex, GLuint dest_layer) {
    if(dest_layer >= layers_) {
        ERROR("Destination layer out of range for texture copy.");
    }
    if(src_tex.internal_format() != internal_format_) {
        ERROR("Non matching internal format for texture copy.");
    }
    if(src_tex.width() != width_ || src_tex.height() != height_) {
        ERROR("Texture size mismatch for texture copy: "
            + std::to_string(src_tex.width()) + "x" + std::to_string(src_tex.height())
            + " vs. "
            + std::to_string(width_) + "x" + std::to_string(height_)
        );
    }

    glCopyImageSubData(
        src_tex.id(),
        src_tex.target(),
        0,
        0, 0, 0,

        id_,
        target_,
        0,
        0, 0, dest_layer,

        width_, height_, 1
    );
}

Texture3D::Texture3D(GLsizei width, GLsizei height, GLsizei depth, GLenum internalformat)
: Texture(GL_TEXTURE_3D),
    width_(width),
    height_(height),
    depth_(depth),
    internal_format_(internalformat)
{
    glTextureStorage3D(id_, 1, internal_format_, width_, height_, depth_);
}