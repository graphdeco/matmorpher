#include "Pencil.h"
#include "MathUtils.h"
#include <iostream>


Pencil::Pencil(int width, int height) {
    program_.addShader("../src/Shaders/simple.vert", GL_VERTEX_SHADER);
    program_.addShader("../src/Shaders/pencil.frag", GL_FRAGMENT_SHADER);
    program_.onReload = [&](){
        program_.setVec4("globalVal", glm::vec4(-1.f));
        setIncrement(increment_);
        setRadius(radius_);
        setCurrentMaterial(currMaterial_);
    };
    program_.link();

    frontBuffer_ = std::make_unique<FBO>(width, height, GL_RGBA32F, GL_RGBA, GL_FLOAT);
    backBuffer_  = std::make_unique<FBO>(width, height, GL_RGBA32F, GL_RGBA, GL_FLOAT);

    plane_.setup();
}

void Pencil::draw() {
    backBuffer_->bind();
    glBindTextureUnit(0, frontBuffer_->texture()->id());
    program_.use();
    plane_.draw();
    backBuffer_->unbind();

    backBuffer_.swap(frontBuffer_);
}

void Pencil::update(float mouseX, float mouseY) {
    program_.setVec2("mousePos", glm::vec2(mouseX, mouseY));
    draw();
    if(onUpdate.has_value())
        onUpdate.value()();
}

void Pencil::reloadShaders() {
    program_.reloadShaders();
    if(onUpdate.has_value())
        onUpdate.value()();
}

void Pencil::setGlobalValue(const std::vector<float>& vals){
    int n = vals.size();
    float v1 = vals[0];
    float v2 = vals[1];
    float v3 = n > 2 ? vals[2] : 0.f;
    float v4 = n > 3 ? vals[3] : 0.f;
    program_.setVec4("globalVal", glm::vec4(v1,v2,v3,v4));
    draw();
    program_.setVec4("globalVal", glm::vec4(-1.f));
    if(onUpdate.has_value())
        onUpdate.value()();
}

void Pencil::setCurrentMaterial(int id) {
    program_.setInt("material", id);
}

void Pencil::setRadius(float r) {
    radius_ = clamp(r, minRadius(), maxRadius());
    program_.setFloat("radius", radius_);
}

void Pencil::setIncrement(float i){
    increment_ = clamp(i, minIncrement(), maxIncrement());
    program_.setFloat("increment", increment_);
}

void Pencil::setWrap(bool wrap){
    program_.setBool("wrap", wrap);
}