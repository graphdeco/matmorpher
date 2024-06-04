#include "EditorView.hpp"
#include "Rendering/Viewport.hpp"
#include <iostream>

EditorView::EditorView(Window* window, float x, float y, float w, float h, SPtr<Morpher> morpher)
: View(window, x, y, w, h),
    morpher_(morpher),
    editor({
        Shader::vert("../src/Shaders/material.vert"),
        Shader::frag("../src/Shaders/material.frag")
    }),
    pencil(std::make_shared<Pencil>(1024, 1024)),
    mouse_relX_(0.f),
    mouse_relY_(0.f),
    mouse_pressed_(false),
    current_shown(0),
    pencil_shown(true),
    pencil_mat(1),
    pencil_incr(0.1f),
    wrap_pencil(false)
{

}

void EditorView::on_mouse_button(int button, int action, int mods) {
    mouse_pressed_ = button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS;
}

void EditorView::on_mouse_position(double xpos, double ypos) {
    float winW = static_cast<float>(window_->width());
    float winH = static_cast<float>(window_->height());
    mouse_relX_ = (xpos - x_*winW)/(w_*winW);
    mouse_relY_ = 1.f - (ypos - y_*winH)/(h_*winH);
}

void EditorView::on_scroll(double xoffset, double yoffset) {
    pencil->set_radius(pencil->radius() + 0.01f*yoffset);
}

void EditorView::draw() {
    static const PatchedPlane plane(32);

    pencil->select_material(pencil_mat);
    pencil->set_increment(pencil_incr);
    pencil->set_wrap(wrap_pencil);

    Morpher& morpher = *morpher_;

    glViewport(x(), y(), width(), height());

    morpher.update(pencil->texture());
    
    morpher["showTexture"] = current_shown;
    morpher["wireframe"] = false;
    morpher["projection"] = glm::mat4(1.f);
    morpher["view"] = glm::mat4(1.f);
    morpher.draw(plane, pencil->texture());

    glBindTextureUnit(0, pencil->texture().id());
    glBindTextureUnit(1, morpher.gbuffer().color(2).id());
    editor["pencilRadius"] = pencil->radius();
    editor["showTexture"] = current_shown;
    editor["mousePos"] = glm::vec2(mouse_relX_, mouse_relY_);
    editor["showTexture"] = current_shown;
    editor["showPencilRadius"] = pencil_shown;
    glUseProgram(editor.id());
    Plane::quad().draw();
    glUseProgram(0);
    glBindTextureUnit(0, 0);
    glBindTextureUnit(1, 0);

    if(mouse_pressed_) {
        pencil->update(mouse_relX_, mouse_relY_);
    }
}

void EditorView::reload_shaders() {
    editor.reload();
    pencil->reload_shaders();
}