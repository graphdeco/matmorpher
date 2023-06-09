#include "RenderView.h"
#include <iostream>

void RenderView::init() {
    camera_ = Camera(5.f, 0.01f, 0.005f, 0.25f);

    program_ = std::make_shared<Program>();
    program_->addShader("../src/Shaders/pbr.vert", GL_VERTEX_SHADER);
    program_->addShader("../src/Shaders/pbr.frag", GL_FRAGMENT_SHADER);
    program_->link();

    mesh_.setup();
}

void RenderView::onMouseButton(int button, int action, int mods) {
    if(button == GLFW_MOUSE_BUTTON_LEFT) {
        if(action == GLFW_PRESS) {
            mousePressed_ = true;
            camera_.newDrag();
        } else if(action == GLFW_RELEASE) {
            mousePressed_ = false;
        }
    }
}

void RenderView::onMousePosition(double xpos, double ypos) {
    if(mousePressed_) {
        float x = static_cast<float>(xpos);
        float y = static_cast<float>(ypos);
        camera_.update(x, y);
    }
}

void RenderView::onScroll(double xoffset, double yoffset) {
    camera_.zoom(static_cast<float>(yoffset));
}

void RenderView::draw(const Material& mat) {
    View::draw();
    
    program_->use();

    glBindTextureUnit(0, mat.color->id());
    glBindTextureUnit(1, mat.normal->id());
    glBindTextureUnit(2, mat.metallic->id());
    glBindTextureUnit(3, mat.roughness->id());

    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    glm::mat4 view = camera_.viewMatrix();
    glm::mat4 model = mesh_.modelMatrix();
    program_->setMat4("projection", projection);
    program_->setMat4("view", view);
    program_->setMat4("model", model);
    program_->setVec3("camPos", camera_.position());

    if(showWireframe_) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    glClearColor(0.55f, 0.62f, 0.72f, 1.);
    mesh_.draw();

    if(showWireframe_){
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void RenderView::showWireframe(bool show) {
    showWireframe_ = show;
    program_->setBool("wireframe", show);
}

void RenderView::reloadShaders() {
    program_->reloadShaders();
}