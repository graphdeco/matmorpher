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

    /// Creates an SSAO filtered/buffer, with the given texture size
    SSAO(GLsizei width, GLsizei height);
    void update(
        const Texture& positions,
        const Texture& normals,
        const glm::mat4& projection
    );
    /// Returns the 2D grayscale texture of the AO strength
    Texture2D& texture() {
        return *static_cast<Texture2D*>(&blur_fbo_.color(0));
    }
    /// Resizes the AO texture
    void resize(GLsizei width, GLsizei height);

private:
    Program ssao_renderer_;
    Program ssao_blurer_;
    FBO ssao_fbo_;
    FBO blur_fbo_;

    std::vector<glm::vec3> ssao_kernel_;
    Texture2D noise_texture_;

    void set_noise_scale();
};