#include "Pencil.hpp"
#include "Maths/Utils.hpp"
#include "Utils/Common.hpp"
#include "Rendering/Viewport.hpp"
#include <iostream>


const float Pencil::min_radius = 0.01f;
const float Pencil::max_radius = 0.5f;
const float Pencil::min_increment = 0.01f;
const float Pencil::max_increment = 0.2f;


Pencil::Pencil(int width, int height)
: pencil_program_({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/pencil.frag")
    }),
    width_(width),
    height_(height),
    front_buffer_(new FBO("pencil_initial_front")),
    back_buffer_(new FBO("pencil_initial_back")),
    radius_(0.1f),
    increment_(0.1f),
    material_index_(1)
{
    front_buffer_->add_color(0, width, height, GL_RGBA32F);
    back_buffer_->add_color(0, width, height, GL_RGBA32F);

    pencil_program_["increment"] = increment_;
    pencil_program_["radius"] = radius_;
    pencil_program_["material"] = material_index_;

    pencil_program_.reload_callback([this](){
        pencil_program_["globalVal"] = glm::vec4(-1.f);
        pencil_program_["increment"] = increment_;
        pencil_program_["radius"] = radius_;
        pencil_program_["material"] = material_index_;
    });
}

Texture& Pencil::texture() const {
    return front_buffer_->color(0);
}

void Pencil::draw() {
    Viewport prev_vp;
    glGetIntegerv(GL_VIEWPORT, (GLint*)&prev_vp);
    glViewport(0, 0, width_, height_);
    glBindFramebuffer(GL_FRAMEBUFFER, back_buffer_->id());
    glBindTextureUnit(0, front_buffer_->color(0).id());
    pencil_program_.use();
    Plane::quad().draw();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(prev_vp.x, prev_vp.y, prev_vp.width, prev_vp.height);

    back_buffer_.swap(front_buffer_);
}

void Pencil::update(float mouseX, float mouseY) {
    pencil_program_["mousePos"] = glm::vec2(mouseX, mouseY);
    draw();
}

void Pencil::set_global_value(const std::vector<float>& vals){
    int n = vals.size();
    if(n > 4) {
        ERROR("Pencil does not support more than 4 values.");
    }
    float v1 = vals[0];
    float v2 = vals[1];
    float v3 = n > 2 ? vals[2] : 0.f;
    float v4 = n > 3 ? vals[3] : 0.f;
    pencil_program_["globalVal"] = glm::vec4(v1,v2,v3,v4);
    draw();
    pencil_program_["globalVal"] = glm::vec4(-1.f);
}

void Pencil::select_material(int index) {
    if(index >= 4) {
        ERROR("Pencil does not support more than 4 materials");
    }
    material_index_ = index;
    pencil_program_["material"] = index;
}

void Pencil::set_radius(float radius) {
    radius_ = clamp(radius, min_radius, max_radius);
    pencil_program_["radius"] = radius_;
}

void Pencil::set_increment(float increment){
    increment_ = clamp(increment, min_increment, max_increment);
    pencil_program_["increment"] = increment_;
}

void Pencil::set_wrap(bool wrap){
    pencil_program_["wrap"] = wrap;
}
