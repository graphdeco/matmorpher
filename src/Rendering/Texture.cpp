#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <exception>
#include <fstream>
#include <vector>
#include <filesystem>
#include "Utils/MathUtils.h"

#define DEBUG

Texture::Texture() {
    glCreateTextures(GL_TEXTURE_2D, 1, &id_);
    #ifdef DEBUG
    std::cout << "Created texture " << id_ << std::endl;
    #endif

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

Texture::~Texture() {
    glDeleteTextures(1, &id_);
    #ifdef DEBUG
    std::cout << "Deleted texture " << id_ << std::endl;
    #endif
}

Texture::Texture(int width, int height, GLenum internalformat)
: width_(width), height_(height) {
    glCreateTextures(GL_TEXTURE_2D, 1, &id_);
    #ifdef DEBUG
    std::cout << "Created texture " << id_ << " of size " << width_ << "x" << height_ << std::endl;
    #endif

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureStorage2D(id_, 1, internalformat, width_, height_);
}

Texture::Texture(int width, int height, GLenum internalformat, GLenum format, GLenum type, void* data)
: width_(width), height_(height) {
    glGenTextures(1, &id_);
    #ifdef DEBUG
    std::cout << "Created texture " << id_ << " of size " << width_ << "x" << height_ << std::endl;
    #endif
    glBindTexture(GL_TEXTURE_2D, id_);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, internalformat, width, height, 0, format, type, data);
    glBindTexture(GL_TEXTURE_2D, 0);
}


Texture8::Texture8(const fs::path path, GLenum internalformat, GLenum format, GLenum type, bool flip)
: Texture() {
    if(!std::filesystem::exists(path)){
        std::cerr << "Couldn't find texture " << path << std::endl;
        throw std::runtime_error("Failed to load texture");
    }
    std::cout << "Loading 8bit image " << path << std::endl;
    stbi_set_flip_vertically_on_load(flip);
    unsigned char* data = stbi_load(path.string().c_str(), &width_, &height_, &nrChannels_, 0);
    if (data){
        glBindTexture(GL_TEXTURE_2D, id_);
        glTexImage2D(GL_TEXTURE_2D, 0, internalformat, width_, height_, 0, format, type, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cerr << "Failed to load image" << std::endl;
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}

Texture16::Texture16(const fs::path path, GLenum internalformat, GLenum format, GLenum type, bool flip)
: Texture() {
    if(!std::filesystem::exists(path)){
        std::cerr << "Couldn't find texture " << path << std::endl;
        throw std::runtime_error("Failed to load texture");
    }
    std::cout << "Loading 16bit image " << path << std::endl;
    stbi_set_flip_vertically_on_load(flip);
    unsigned short* data = stbi_load_16(path.string().c_str(), &width_, &height_, &nrChannels_, 0);
    if (data){
        glBindTexture(GL_TEXTURE_2D, id_);
        glTexImage2D(GL_TEXTURE_2D, 0, internalformat, width_, height_, 0, format, type, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cerr << "Failed to load image" << std::endl;
    }
    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(false);
}


WarpgridTexture::WarpgridTexture(const fs::path path)
: Texture() {
    std::ifstream file(path);
    if(!file.is_open()) {
        std::cerr << "Couldn't open file " << path << std::endl;
        throw std::runtime_error("Failed to open wrapgrid");
    }

    GLsizei nvertices;
    file >> nvertices;

    GLsizei width = floorSqrt(nvertices);
    GLsizei height = width;

    #ifdef DEBUG
    std::cout << "Loading warp grid of size "
              << width << "x" << height
              << " into texture " << id_ << std::endl;
    #endif

    std::vector<GLfloat> points;
    points.reserve(2 * nvertices);

    GLfloat x, y;
    while(file >> x >> y){
        points.push_back(x);
        points.push_back(y);
    }

    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTextureStorage2D(id_, 1, GL_RG32F, width, height);
    glTextureSubImage2D(id_, 0, 0, 0, width, height, GL_RG, GL_FLOAT, points.data());
}