#include "RenderView.h"
#include <iostream>

void RenderView::init() {
    camera_ = Camera(5.f, 0.01f, 0.005f, 0.25f);

    program_ = std::make_shared<Program>();
    program_->addShader("../src/Shaders/matmorpher.vert", GL_VERTEX_SHADER);
    program_->addShader("../src/Shaders/matmorpher.frag", GL_FRAGMENT_SHADER);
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

void RenderView::draw(SPtr<Morpher> morpher, SPtr<Texture> mixmap) {
    View::draw();
    
    program_->use();

    glBindTextureUnit(0,  morpher->displacement()->id());
    glBindTextureUnit(1,  mixmap->id());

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

    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    program_->setMat4("projection", projection);
    program_->setMat4("view", camera_.viewMatrix());
    program_->setMat4("model", mesh_.modelMatrix());
    program_->setVec3("camPos", camera_.position());
    program_->setFloat("textureSize", 4096.f);
    program_->setFloat("hf1", morpher->morphableMat1.heightFactor);
    program_->setFloat("hf2", morpher->morphableMat2.heightFactor);
    program_->setInt("showTexture", -1);

    if(showWireframe_) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    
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