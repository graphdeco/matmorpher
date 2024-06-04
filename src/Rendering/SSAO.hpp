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
        const Texture2D& positions,
        const Texture2D& normals,
        const glm::mat4& projection,
        const glm::mat4& view
    );
    Texture2D& texture() { return *dynamic_cast<Texture2D*>(&blur_fbo_.color(0)); }
    void resize(GLsizei width, GLsizei height);
    void reload_shaders();

private:
    Program ssao_renderer_;
    Program ssao_blurer_;
    FBO ssao_fbo_;
    FBO blur_fbo_;

    glm::vec2 noise_scale_;

    std::vector<glm::vec3> ssao_kernel_;
    Texture2D noise_texture_;
};