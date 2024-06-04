#include "RenderView.hpp"
#include "MainWindow.hpp"
#include <iostream>


RenderView::RenderView(Window* window, float x, float y, float w, float h,
    Morpher& morpher, Pencil& pencil)
: View(window, x, y, w, h),
    morpher_(morpher),
    renderer_({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/lighting.frag")
    }),
    mouse_pressed_(false),
    mouse_button_(-1),
    camera_(5.f, 0.01f, 0.005f, 0.25f),
    meshes_({
        {Meshes::plane, std::make_shared<PatchedPlane>(32)},
        {Meshes::sphere, std::make_shared<PatchedSphere>(64, 64, 1.f)}
    }),
    current_mesh_(Meshes::plane),
    show_wireframe_(false),
    pencil_(pencil)
{

}

void RenderView::on_mouse_button(int button, int action, int mods) {
    switch(action) {
    case GLFW_PRESS:
        mouse_pressed_ = true;
        camera_.new_drag();
        break;
    case GLFW_RELEASE:
        mouse_pressed_ = false;
        break;
    }
    mouse_button_ = button;
}

void RenderView::on_mouse_position(double xpos, double ypos) {
    if(!mouse_pressed_) return;

    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    switch(mouse_button_){
    case GLFW_MOUSE_BUTTON_LEFT:
        camera_.update(x, y, Camera::Mode::rotate_around);
        break;
    case GLFW_MOUSE_BUTTON_MIDDLE:
        camera_.update(x, y, Camera::Mode::drag_center);
        break;
    }
}

void RenderView::on_parent_window_resize() {
    morpher_.resize(width(), height());
}

void RenderView::on_scroll(double xoffset, double yoffset) {
    camera_.zoom(static_cast<float>(yoffset));
}

void RenderView::draw() {
    glViewport(x(), y(), width(), height());
    
    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    morpher_["projection"] = projection;
    morpher_["view"] = camera_.view_matrix();
    morpher_["showTexture"] = -1;

    morpher_["wireframe"] = show_wireframe_;
    if(show_wireframe_) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    morpher_.draw(*meshes_.at(current_mesh_), pencil_.texture());
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    renderer_["camPos"] = camera_.position();
    renderer_["colorOnly"] = show_wireframe_;

    const FBO& gbuf = morpher_.gbuffer();
    glBindTextureUnit(0, gbuf.depth().id());
    glBindTextureUnit(1, gbuf.color(0).id());
    glBindTextureUnit(2, gbuf.color(1).id());
    glBindTextureUnit(3, gbuf.color(2).id());
    glBindTextureUnit(4, gbuf.color(3).id());
    glBindTextureUnit(5, gbuf.color(4).id());
    glBindTextureUnit(6, gbuf.color(5).id());
    
    glUseProgram(renderer_.id());
    Plane::quad().draw();
    glUseProgram(0);
}

void RenderView::show_wireframe(bool show) {
    show_wireframe_ = show;
}

void RenderView::select_mesh(Meshes mesh) {
    current_mesh_ = mesh;
}