#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <memory>

#include "Texture.hpp"
#include "Program.hpp"
#include "Utils/Common.hpp"
#include "FBO.hpp"


class SSAO
{
public:
    float radius;
    float bias;
    float power;
    
    SSAO(GLsizei width, GLsizei height);
    void update(
        const Texture& positions,
        const Texture& normals,
        const glm::mat4& projection
    );
    Texture2D& texture() {
        return *static_cast<Texture2D*>(&blur_fbo_.color(0));
    }
    void resize(GLsizei width, GLsizei height);
    void reload_shaders();

private:
    Program ssao_renderer_;
    Program ssao_blurer_;
    FBO ssao_fbo_;
    FBO blur_fbo_;

    std::vector<glm::vec3> ssao_kernel_;
    Texture2D noise_texture_;

    void set_noise_scale();
};