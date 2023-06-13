#include "EditorView.h"
#include <iostream>

EditorView::EditorView(Window* window, float x, float y, float w, float h, Morpher& morpher)
: View(window, x, y, w, h), pencil_(1024, 1024), morpher_(morpher) {
    editor_.addShader("../src/Shaders/material.vert", GL_VERTEX_SHADER);
    editor_.addShader("../src/Shaders/material.frag", GL_FRAGMENT_SHADER);
    editor_.link();

    plane_.setup();
}

void EditorView::onMouseButton(int button, int action, int mods) {
    mousePressed_ = button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS;
}

void EditorView::onMousePosition(double xpos, double ypos) {
    float winW = static_cast<float>(window_->width());
    float winH = static_cast<float>(window_->height());
    mouseRelX_ = (xpos - x_*winW)/(w_*winW);
    mouseRelY_ = 1.f - (ypos - y_*winH)/(h_*winH);
}

void EditorView::onScroll(double xoffset, double yoffset) {
    pencil_.setRadius(pencil_.radius() + 0.01f*yoffset);
}

void EditorView::draw() {
    glBindTextureUnit(0,  morpher_.displacement()->id());
    glBindTextureUnit(1,  pencil_.texture()->id());

    glBindTextureUnit(2,  morpher_.morphableMat1.gcolor->id());
    glBindTextureUnit(3,  morpher_.morphableMat1.invCDF->id());
    glBindTextureUnit(4,  morpher_.morphableMat1.metallic->id());
    glBindTextureUnit(5,  morpher_.morphableMat1.roughness->id());
    glBindTextureUnit(6,  morpher_.morphableMat1.height->id());
    glBindTextureUnit(7,  morpher_.morphableMat1.normal->id());

    glBindTextureUnit(8,  morpher_.morphableMat2.gcolor->id());
    glBindTextureUnit(9,  morpher_.morphableMat2.invCDF->id());
    glBindTextureUnit(10, morpher_.morphableMat2.metallic->id());
    glBindTextureUnit(11, morpher_.morphableMat2.roughness->id());
    glBindTextureUnit(12, morpher_.morphableMat2.height->id());
    glBindTextureUnit(13, morpher_.morphableMat2.normal->id());

    const FBOProgram& renderer = morpher_.renderer();
    renderer.setFloat("hf1", morpher_.morphableMat1.heightFactor);
    renderer.setFloat("hf2", morpher_.morphableMat2.heightFactor);
    renderer.setInt("showTexture", currentShown_);
    renderer.draw(plane_);

    View::draw();

    editor_.use();
    glBindTextureUnit(2, morpher_.warpmap->id());
    glBindTextureUnit(3, renderer.texture()->id());
    editor_.setInt("showTexture", currentShown_);
    editor_.setFloat("pencilRadius", pencil_.radius());
    editor_.setVec2("mousePos", glm::vec2(mouseRelX_, mouseRelY_));
    plane_.draw();

    if(mousePressed_) {
        pencil_.update(mouseRelX_, mouseRelY_);
    }
}

void EditorView::setTextureShown(int what) {
    currentShown_ = what;
}

void EditorView::reloadShaders() {
    editor_.reloadShaders();
    pencil_.reloadShaders();
}