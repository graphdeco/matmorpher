#include "EditorView.hpp"
#include "Utils/Viewport.hpp"
#include <iostream>

EditorView::EditorView(Window* window, float x, float y, float w, float h, Morpher& morpher)
: View(window, x, y, w, h),
    editor_({
        Shader::vert("../src/Shaders/material.vert"),
        Shader::frag("../src/Shaders/material.frag")
    }),
    patched_plane_(32),
    pencil_(1024, 1024),
    mouse_relX_(0.f),
    mouse_relY_(0.f),
    mouse_pressed_(false),
    current_shown_(0),
    morpher_(morpher),
    material_render_(width(), height())
{
    material_render_.add_color(0, GL_RGBA32F);
}

void EditorView::on_parent_window_resize() {
    material_render_.resize(width(), height());
    material_render_.add_color(0, GL_RGBA32F);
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
    pencil_.set_radius(pencil_.radius() + 0.01f*yoffset);
}

void EditorView::draw_view() {
    morpher_.update(pencil_.texture());

    glBindFramebuffer(GL_FRAMEBUFFER, material_render_.id());
    set_viewport(0, 0, material_render_.width(), material_render_.height());
    morpher_["showTexture"] = current_shown_;
    morpher_.draw(patched_plane_, pencil_.texture());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    restore_viewport();

    glBindTextureUnit(0, pencil_.texture().id());
    glBindTextureUnit(1, material_render_.color(0).id());
    editor_["pencilRadius"] = pencil_.radius();
    editor_["mousePos"] = glm::vec2(mouse_relX_, mouse_relY_);
    glUseProgram(editor_.id());
    Plane::quad().draw();
    glUseProgram(0);
    glBindTextureUnit(0, 0);
    glBindTextureUnit(1, 0);

    if(mouse_pressed_) {
        pencil_.update(mouse_relX_, mouse_relY_);
    }
}

void EditorView::set_texture_shown(int what) {
    current_shown_ = what;
    editor_["showTexture"] = what;
}

void EditorView::show_pencil_radius(bool show) {
    editor_["showPencilRadius"] = show;
}

void EditorView::reload_shaders() {
    editor_.reload();
    pencil_.reload_shaders();
}