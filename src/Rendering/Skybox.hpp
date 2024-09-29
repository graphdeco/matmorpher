#pragma once

#include "Texture.hpp"
#include "Program.hpp"
#include "Mesh.hpp"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <filesystem>

class Skybox
{
public:
    Skybox(const std::filesystem::path& hrdMap);
    const HDRCubemap& cubemap() const { return cubemap_; }
    Program& renderer() { return renderer_; }
    void draw(const glm::mat4& projection, const glm::mat4& view);

private:
    HDRCubemap cubemap_;
    Program renderer_;
    Cube cube_;
};