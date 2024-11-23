#include "IBL.hpp"
#include "Skybox.hpp"
#include "Utils/Common.hpp"
#include "Program.hpp"

#include <memory>
#include <iostream>


IBL::IBL(const Skybox& skybox) {
    static Program irradiance_precompute({
        Shader::vert("../src/Shaders/cubemap.vert"),
        Shader::frag("../src/Shaders/irradiance.frag")
    });

    std::cout << "Precomputing IBL irradiance" << std::endl;
    generate_irradiance_map(skybox);
    std::cout << "Done." << std::endl;

    std::cout << "Prefiltering IBL specular" << std::endl;
    generate_prefilter_map(skybox);
    std::cout << "Done." << std::endl;

    brdf_lut_ = std::make_shared<Texture8>("../src/Assets/ibl_brdf_lut.png", GL_RGB, true);
}

void IBL::generate_irradiance_map(const Skybox& skybox) {
    irradiance_ = std::make_shared<Cubemap>(32, GL_RGB16);
    GLuint id = irradiance_->id();
    GLsizei resolution = irradiance_->width();

    static Program irradiance_precompute({
        Shader::vert("../src/Shaders/cubemap.vert"),
        Shader::frag("../src/Shaders/irradiance.frag")
    });

    GLuint captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution, resolution);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    glTextureStorage2D(id, 1, irradiance_->internal_format(), resolution, resolution);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glBindTextureUnit(0, skybox.cubemap().id());

    irradiance_precompute.use();
    irradiance_precompute["projection"] = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);

    glViewport(0, 0, resolution, resolution);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);

    irradiance_->foreach_face([id](int i, const glm::mat4& view) {
        irradiance_precompute["view"] = view;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, id, 0);
        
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

    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);
}

void IBL::generate_prefilter_map(const Skybox& skybox) {
    prefilter_ = std::make_shared<Cubemap>(128, GL_RGB16F);
    GLuint id = irradiance_->id();
    GLsizei resolution = irradiance_->width();

    static Program prefilter_shader({
        Shader::vert("../src/Shaders/cubemap.vert"),
        Shader::frag("../src/Shaders/prefilter.frag")
    });

    GLuint captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution, resolution);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    glBindTexture(GL_TEXTURE_CUBE_MAP, prefilter_->id());
    for (unsigned int i = 0; i < 6; i++) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 128, 128, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    prefilter_shader.use();
    prefilter_shader["projection"] = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.cubemap().id());

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    unsigned int max_mip_levels = 5;
    for (unsigned int mip = 0; mip < max_mip_levels; ++mip)
    {
        // reisze framebuffer according to mip-level size.
        unsigned int mip_width  = 128 * std::pow(0.5, mip);
        unsigned int mip_height = 128 * std::pow(0.5, mip);
        glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, mip_width, mip_height);
        glViewport(0, 0, mip_width, mip_height);

        float roughness = (float)mip / (float)(max_mip_levels - 1);
        prefilter_shader["roughness"] = roughness;
        
        prefilter_->foreach_face([this, mip](int i, const glm::mat4& view){
            prefilter_shader["view"] = view;
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                                GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, prefilter_->id(), mip);

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            Cube::unit().draw();
        });
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);
}