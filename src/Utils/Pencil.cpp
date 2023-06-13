#include "Pencil.h"
#include "MathUtils.h"
#include <iostream>


Pencil::Pencil(int width, int height) {
    program_.addShader("../src/Shaders/simple.vert", GL_VERTEX_SHADER);
    program_.addShader("../src/Shaders/pencil.frag", GL_FRAGMENT_SHADER);
    program_.onReload = [&](){
        program_.setFloat("globalVal", -1.f);
        program_.setFloat("increment", 0.1);
        setRadius(radius_);
    };
    program_.link();

    frontBuffer_ = std::make_unique<FBO>(width, height, GL_RGB32F, GL_RGB, GL_FLOAT);
    backBuffer_  = std::make_unique<FBO>(width, height, GL_RGB32F, GL_RGB, GL_FLOAT);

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

void Pencil::setGlobalValue(float val) {
    program_.setFloat("globalVal", val);
    draw();
    program_.setFloat("globalVal", -1.f);
    if(onUpdate.has_value())
        onUpdate.value()();
}

void Pencil::setCurrentMaterial(int id) {
    if(id == 0) {
        program_.setFloat("increment", -0.1f);
    } else {
        program_.setFloat("increment",  0.1f);
    }
}

void Pencil::setRadius(float r) {
    radius_ = clamp(r, 0.01f, 0.5f);
    program_.setFloat("radius", radius_);
}