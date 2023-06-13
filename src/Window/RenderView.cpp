#include "RenderView.h"
#include <iostream>

RenderView::RenderView(Window* window, float x, float y, float w, float h, Morpher& morpher)
: View(window, x, y, w, h), camera_(5.f, 0.01f, 0.005f, 0.25f), morpher_(morpher) {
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

void RenderView::draw(SPtr<Texture> mixmap) {
    View::draw();
    
    const Program& renderer = morpher_.renderer();
    renderer.use();

    glBindTextureUnit(0,  morpher_.displacement()->id());
    glBindTextureUnit(1,  mixmap->id());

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

    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    renderer.setMat4("projection", projection);
    renderer.setMat4("view", camera_.viewMatrix());
    renderer.setMat4("model", mesh_.modelMatrix());
    renderer.setVec3("camPos", camera_.position());
    renderer.setFloat("textureSize", 4096.f);
    renderer.setFloat("hf1", morpher_.morphableMat1.heightFactor);
    renderer.setFloat("hf2", morpher_.morphableMat2.heightFactor);
    renderer.setInt("showTexture", -1);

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
    morpher_.renderer().setBool("wireframe", show);
}