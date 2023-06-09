#include "MaterialView.h"
#include <iostream>

void MaterialView::init() {
    program_ = std::make_shared<Program>();
    program_->addShader("../src/Shaders/material.vert", GL_VERTEX_SHADER);
    program_->addShader("../src/Shaders/material.frag", GL_FRAGMENT_SHADER);
    program_->link();

    plane_.setup();

    pencil_ = std::make_shared<Pencil>(1024, 1024);
}

void MaterialView::onMouseButton(int button, int action, int mods) {
    mousePressed_ = button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS;
}

void MaterialView::onMousePosition(double xpos, double ypos) {
    float winW = static_cast<float>(window_->width());
    float winH = static_cast<float>(window_->height());
    mouseRelX_ = (xpos - x_*winW)/(w_*winW);
    mouseRelY_ = 1.f - (ypos - y_*winH)/(h_*winH);
}

void MaterialView::onScroll(double xoffset, double yoffset) {
    pencil_->setRadius(pencil_->radius() + 0.01f*yoffset);
}

void MaterialView::draw(const Material& mat, SPtr<Texture> warpmap) {
    View::draw();

    program_->use();
    glBindTextureUnit(0, mat.color->id());
    glBindTextureUnit(1, mat.gcolor->id());
    glBindTextureUnit(2, mat.height->id());
    glBindTextureUnit(3, mat.metallic->id());
    glBindTextureUnit(4, mat.normal->id());
    glBindTextureUnit(5, mat.roughness->id());
    glBindTextureUnit(6, warpmap->id());
    glBindTextureUnit(7, pencil_->texture()->id());
    program_->setInt("what", currentShown_);
    program_->setFloat("pencilRadius", pencil_->radius());
    program_->setVec2("mousePos", glm::vec2(mouseRelX_, mouseRelY_));

    plane_.draw();

    if(mousePressed_) {
        pencil_->update(mouseRelX_, mouseRelY_);
    }
}

void MaterialView::setTextureShown(int what) {
    currentShown_ = what;
}

void MaterialView::reloadShaders() {
    program_->reloadShaders();
    pencil_->reloadShaders();
}