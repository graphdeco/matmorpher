#include "MaterialView.h"
#include <iostream>

void MaterialView::init() {
    renderer_ = std::make_shared<FBOProgram>(1024, 1024, GL_RGBA32F, GL_RGB, GL_FLOAT);
    renderer_->addShader("../src/Shaders/matmorpher.vert", GL_VERTEX_SHADER);
    renderer_->addShader("../src/Shaders/matmorpher.frag", GL_FRAGMENT_SHADER);
    renderer_->link();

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

void MaterialView::draw(SPtr<Morpher> morpher) {
    glBindTextureUnit(0,  morpher->displacement()->id());
    glBindTextureUnit(1,  pencil_->texture()->id());

    glBindTextureUnit(2,  morpher->morphableMat1.gcolor->id());
    glBindTextureUnit(3,  morpher->morphableMat1.invCDF->id());
    glBindTextureUnit(4,  morpher->morphableMat1.metallic->id());
    glBindTextureUnit(5,  morpher->morphableMat1.roughness->id());
    glBindTextureUnit(6,  morpher->morphableMat1.height->id());
    glBindTextureUnit(7,  morpher->morphableMat1.normal->id());

    glBindTextureUnit(8,  morpher->morphableMat2.gcolor->id());
    glBindTextureUnit(9,  morpher->morphableMat2.invCDF->id());
    glBindTextureUnit(10, morpher->morphableMat2.metallic->id());
    glBindTextureUnit(11, morpher->morphableMat2.roughness->id());
    glBindTextureUnit(12, morpher->morphableMat2.height->id());
    glBindTextureUnit(13, morpher->morphableMat2.normal->id());

    renderer_->setFloat("hf1", morpher->morphableMat1.heightFactor);
    renderer_->setFloat("hf2", morpher->morphableMat2.heightFactor);
    renderer_->setInt("showTexture", currentShown_);
    renderer_->draw(plane_);

    View::draw();

    program_->use();
    glBindTextureUnit(2, morpher->warpmap->id());
    glBindTextureUnit(3, renderer_->texture()->id());
    program_->setInt("showTexture", currentShown_);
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
    renderer_->reloadShaders();
}