#include <random>
#include <glm/glm.hpp>
#include <iostream>

#include "SSAO.hpp"
#include "Maths/Utils.hpp"
#include "Texture.hpp"
#include "Program.hpp"
#include "Mesh.hpp"


SSAO::SSAO(GLsizei width, GLsizei height)
: ssao_renderer_({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/ssao.frag")
    }),
    ssao_blurer_({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/blur.frag")
    }),
    ssao_fbo_("ssao"),
    blur_fbo_("blur"),
    noise_texture_(4, 4, GL_RGBA32F),
    radius(0.05f),
    bias(0.0005f),
    power(4.f)
{
    // random floats between [0.0, 1.0]
    std::uniform_real_distribution<float> random_floats(0.f, 1.f);
    std::default_random_engine generator;

    ssao_kernel_.reserve(64);
    for(int i = 0; i < 64; i++) {
        glm::vec3 sample(
            random_floats(generator) * 2.f - 1.f, 
            random_floats(generator) * 2.f - 1.f, 
            random_floats(generator)
        );
        sample = glm::normalize(sample);
        sample *= random_floats(generator);
        float scale = (float)i / 64.0; 
        scale = lerp(0.1f, 1.0f, scale * scale);
        sample *= scale;
        ssao_kernel_.push_back(sample);
    }

    GLsizei w = noise_texture_.width();
    GLsizei h = noise_texture_.height();
    std::vector<glm::vec3> ssao_noise;
    ssao_noise.reserve(w*h);
    for(int i = 0; i < w*h; i++){
        glm::vec3 noise(
            random_floats(generator) * 2.f - 1.f, 
            random_floats(generator) * 2.f - 1.f, 
            0.0f);
        ssao_noise.push_back(noise);
    }

    GLuint id = noise_texture_.id();
    glTextureSubImage2D(id, 0, 0, 0, w, h, GL_RGB, GL_FLOAT, ssao_noise.data());
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_REPEAT);

    ssao_fbo_.add_color(0, width, height, GL_RGBA32F);
    blur_fbo_.add_color(0, width, height, GL_RGBA32F);

    ssao_renderer_["samples"] = ssao_kernel_;
    set_noise_scale();

    std::cout << "Created SSAO of size " << width << "x" << height << std::endl;
}

void SSAO::update(
    const Texture& positions,
    const Texture& normals,
    const glm::mat4& projection
) {
    glBindTextureUnit(0, positions.id());
    glBindTextureUnit(1, normals.id());
    glBindTextureUnit(2, noise_texture_.id());

    ssao_renderer_["projection"] = projection;
    ssao_renderer_["radius"] = radius;
    ssao_renderer_["bias"] = bias;
    ssao_renderer_["power"] = power;

    glBindFramebuffer(GL_FRAMEBUFFER, ssao_fbo_.id());
    glUseProgram(ssao_renderer_.id());
    Plane::quad().draw();

    glBindTextureUnit(0, ssao_fbo_.color(0).id());
    glBindFramebuffer(GL_FRAMEBUFFER, blur_fbo_.id());
    glUseProgram(ssao_blurer_.id());
    Plane::quad().draw();

    glUseProgram(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SSAO::resize(GLsizei width, GLsizei height) {
    ssao_fbo_.add_color(0, width, height, GL_RGBA32F);
    blur_fbo_.add_color(0, width, height, GL_RGBA32F);
    set_noise_scale();
}

void SSAO::reload_shaders() {
    ssao_renderer_.reload();
    ssao_blurer_.reload();

    ssao_renderer_["samples"] = ssao_kernel_;
    set_noise_scale();
}

void SSAO::set_noise_scale() {
    float scaleX = (float)texture().width()/(float)noise_texture_.width();
    float scaleY = (float)texture().height()/(float)noise_texture_.height();
    ssao_renderer_["noiseScale"] = glm::vec2(scaleX, scaleY);
}