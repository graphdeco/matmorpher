#include "RenderView.h"
#include <iostream>

RenderView::RenderView(Window* window, float x, float y, float w, float h, Morpher& morpher)
: View(window, x, y, w, h), camera_(5.f, 0.01f, 0.005f, 0.25f), morpher_(morpher) {
    planeMesh_.setup();
    sphereMesh_.setup();
}

void RenderView::onMouseButton(int button, int action, int mods) {
    if(action == GLFW_PRESS) {
        mousePressed_ = true;
        camera_.newDrag();
    } else if(action == GLFW_RELEASE) {
        mousePressed_ = false;
    }
    mouseButton_ = button;
}

void RenderView::onMousePosition(double xpos, double ypos) {
    if(!mousePressed_) return;

    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    if(mouseButton_ == GLFW_MOUSE_BUTTON_LEFT) {
        camera_.update(x, y, Camera::MoveMode::RotateAround);
    } else if(mouseButton_ == GLFW_MOUSE_BUTTON_MIDDLE) {
        camera_.update(x, y, Camera::MoveMode::DragCenter);
    }
}

void RenderView::onScroll(double xoffset, double yoffset) {
    camera_.zoom(static_cast<float>(yoffset));
}

void RenderView::draw(SPtr<Texture> mixmap) {
    View::draw();
    
    const Program& renderer = morpher_.renderer();
    renderer.use();

    morpher_.bindTextures(mixmap);

    Mesh* mesh_;
    switch (renderedMesh_)
    {
    case RenderMesh::plane:
        mesh_ = &planeMesh_;
        break;
    case RenderMesh::sphere:
        mesh_ = &sphereMesh_;
        break;
    default:
        mesh_ = &planeMesh_;
        break;
    }

    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    renderer.setMat4("projection", projection);
    renderer.setMat4("view", camera_.viewMatrix());
    renderer.setMat4("model", mesh_->modelMatrix());
    renderer.setVec3("camPos", camera_.position());
    renderer.setInt("showTexture", -1);

    if(showWireframe_) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    
    mesh_->draw();

    if(showWireframe_){
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void RenderView::showWireframe(bool show) {
    showWireframe_ = show;
    morpher_.renderer().setBool("wireframe", show);
}

void RenderView::setRenderedMesh(RenderMesh mesh) {
    renderedMesh_ = mesh;
}