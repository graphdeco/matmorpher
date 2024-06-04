#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <exception>
#include <fstream>
#include <vector>
#include <filesystem>
#include <initializer_list>

#include "Texture.hpp"
#include "Utils/Error.hpp"


Texture::Texture(GLenum target) : target_(target) {
    glCreateTextures(target_, 1, &id_);
    std::cout << "Created texture " << id_ << std::endl;

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

Texture::~Texture() {
    glDeleteTextures(1, &id_);
    std::cout << "Deleted texture " << id_ << std::endl;
}


Texture2D::Texture2D() : Texture(GL_TEXTURE_2D) {

}

Texture2D::Texture2D(GLsizei width, GLsizei height, GLenum internalformat)
: Texture(GL_TEXTURE_2D), width_(width), height_(height), internalformat_(internalformat) {
    glCreateTextures(GL_TEXTURE_2D, 1, &id_);
    std::cout << "Created texture " << id_ << " of size " << width_ << "x" << height_ << std::endl;

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureStorage2D(id_, 1, internalformat, width_, height_);
}

Texture2D::Texture2D(GLsizei width, GLsizei height, GLenum internalformat, void* data, GLenum format, GLenum type)
: Texture(GL_TEXTURE_2D), width_(width), height_(height), internalformat_(internalformat) {
    glGenTextures(1, &id_);
    std::cout << "Created texture " << id_ << " of size " << width_ << "x" << height_ << std::endl;
    
    glBindTexture(GL_TEXTURE_2D, id_);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, internalformat, width, height, 0, format, type, data);
    glBindTexture(GL_TEXTURE_2D, 0);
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

Texture8::Texture8(const fs::path path, GLenum format, bool flip)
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

        internalformat_ = [&format](){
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
        glTexImage2D(GL_TEXTURE_2D, 0, internalformat_, width_, height_, 0, image_format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        std::cout << "Loaded 8 bit image " << path << std::endl;

    } else {
        ERROR("Failed to load image");
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}

Texture16::Texture16(const fs::path path, GLenum format, bool flip)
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

        internalformat_ = [&format](){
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
        glTexImage2D(GL_TEXTURE_2D, 0, internalformat_, width_, height_, 0, image_format, GL_UNSIGNED_SHORT, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        std::cout << "Loaded 16 bit image " << path << std::endl;

    } else {
        ERROR("Failed to load image");
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}
