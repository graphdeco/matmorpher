#include "Skybox.hpp"
#include "Texture.hpp"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <filesystem>

Skybox::Skybox(const std::filesystem::path& hdrMap)
: cubemap_(hdrMap),
  renderer_({
    Shader::vert("../src/Shaders/skybox.vert"),
    Shader::frag("../src/Shaders/skybox.frag"),
  }),
  cube_()
{

}

void Skybox::draw(const glm::mat4& projection, const glm::mat4& view) {
    glDepthMask(GL_FALSE);
    renderer_.use();
    renderer_["projection"] = projection;
    renderer_["view"] = view;
    glBindTextureUnit(0, cubemap_.id());
    cube_.draw();
    glDepthMask(GL_TRUE);
}