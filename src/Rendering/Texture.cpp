#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <exception>
#include <fstream>
#include <vector>
#include <filesystem>
#include <initializer_list>
#include <glm/glm.hpp>
#include <string> 

#include "Texture.hpp"
#include "Utils/Common.hpp"
#include "Program.hpp"
#include "Mesh.hpp"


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


Cubemap::Cubemap(GLsizei resolution, GLenum internalformat)
: Texture(GL_TEXTURE_CUBE_MAP),
  resolution_(resolution),
  internal_format_(internalformat)
{

}

// void Cubemap::initialize_faces() {
//     glGenFramebuffers(1, &captureFBO_);
//     glGenRenderbuffers(1, &captureRBO_);

//     glBindFramebuffer(GL_FRAMEBUFFER, captureFBO_);
//     glBindRenderbuffer(GL_RENDERBUFFER, captureRBO_);
//     glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution_, resolution_);
//     glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO_);

//     glTextureStorage2D(id_, 1, internal_format_, resolution_, resolution_);
//     glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
//     glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
//     glTextureParameteri(id_, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
//     glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//     glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

//     // Check for OpenGL errors
//     GLenum error = glGetError();
//     if (error != GL_NO_ERROR) {
//         ERROR("OpenGL error in initialize_faces: " + std::to_string(error));
//     }

//     // Check framebuffer completeness
//     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
//         ERROR("Framebuffer is not complete!");
//     }
// }

// void Cubemap::update_faces(Program& face_renderer) {
//     glm::mat4 capture_projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
//     glm::mat4 capture_views[] = 
//     {
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
//         glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
//     };

//     static Cube unit_cube;

//     std::cout << "Generating cubemap sides..." << std::endl;

//     face_renderer.use();
//     face_renderer["projection"] = capture_projection;

//     glViewport(0, 0, resolution_, resolution_); // don't forget to configure the viewport to the capture dimensions.
//     glDisable(GL_SCISSOR_TEST);
//     glEnable(GL_DEPTH_TEST);
//     glDepthFunc(GL_LEQUAL);
//     glBindFramebuffer(GL_FRAMEBUFFER, captureFBO_);

//     for (unsigned int i = 0; i < 6; ++i) {
//         face_renderer["view"] = capture_views[i];
//         glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
//                             GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, id_, 0);
        
//         // Check for OpenGL errors after each face render
//         GLenum error = glGetError();
//         if (error != GL_NO_ERROR) {
//             ERROR(
//                 "OpenGL error in update_faces for face " + std::to_string(i)
//                 + ": " + std::to_string(error)
//             );
//         }

//         glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

//         unit_cube.draw();
//     }
//     glBindFramebuffer(GL_FRAMEBUFFER, 0);

//     std::cout << "Done." << std::endl;
// }

// void Cubemap::finalize_faces() {
//     glDeleteFramebuffers(1, &captureFBO_);
//     glDeleteRenderbuffers(1, &captureRBO_);
// }

void Cubemap::foreach_face(const std::function<void(int, const glm::mat4&)>& fn) {
    glm::mat4 capture_views[] = 
    {
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
    };

    for (unsigned int i = 0; i < 6; ++i) {
        fn(i, capture_views[i]);
    }
}

HDRCubemap::HDRCubemap(const fs::path& path) : Cubemap(512, GL_RGB16F) {
    // Adapted from: https://learnopengl.com/PBR/IBL/Diffuse-irradiance

    std::cout << "Loading HDR cubemap from " << path << std::endl;

    stbi_set_flip_vertically_on_load(true);
    GLint width, height, nr_components;
    float *data = stbi_loadf(path.string().c_str(), &width, &height, &nr_components, 0);
    GLuint hdr_texture;
    if (data) {
        glGenTextures(1, &hdr_texture);
        glBindTexture(GL_TEXTURE_2D, hdr_texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, data);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        ERROR("Failed to load HDR image from " + path.string());
    }

    static Program cubemap_converter({
        Shader::vert("../src/Shaders/cubemap.vert"),
        Shader::frag("../src/Shaders/hdrcubemap.frag")
    });
    
    // convert HDR equirectangular environment map to cubemap equivalent
    GLuint captureFBO, captureRBO;

    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution_, resolution_);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    glTextureStorage2D(id_, 1, internal_format_, resolution_, resolution_);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glBindTextureUnit(0, hdr_texture);

    cubemap_converter.use();
    cubemap_converter["projection"] = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);

    glViewport(0, 0, resolution_, resolution_); // don't forget to configure the viewport to the capture dimensions.
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);

    foreach_face([this](int i, const glm::mat4& view) {
        cubemap_converter["view"] = view;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, id_, 0);
        
        // Check for OpenGL errors after each face render
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            ERROR(
                "OpenGL error in update_faces for face " + std::to_string(i)
                + ": " + std::to_string(error)
            );
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Cube::unit().draw();
    });

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    std::cout << "Done." << std::endl;

    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);

    glDeleteTextures(1, &hdr_texture);
}