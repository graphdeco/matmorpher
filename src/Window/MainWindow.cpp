#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <iostream>
#include <sstream>
#include <optional>
#include <filesystem>
#include <glm/glm.hpp>
#include <functional>

#include <filesystem>

#define STBI_MSC_SECURE_CRT
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "MainWindow.hpp"
#include "Maths/Remap.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"


using Meshes = RenderView::Meshes;
using Background = RenderView::Background;


MainWindow::MainWindow(
    GLFWwindow* handle,
    GLsizei m_width,
    GLsizei m_height,
    const std::vector<std::string>& materials
) : Window(handle),
    morpher_(materials, m_width, m_height),
    interps(materials.size(), 0.f),
    screenshot_mode(full),
    use_linear(false),
    pencil_mat(1),
    pencil_incr(0.1f),
    wrap_pencil(false),
    gui_on(true),
    tess_level(16)
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);
    
    editor_view_ = std::make_shared<EditorView>(
        this, 0.5f, 0.f, 0.5f, 1.f, morpher_
    );

    Pencil& pencil = editor_view_->pencil;
    render_view_ = std::make_shared<RenderView>(
        this, 0.f, 0.f, 0.5f, 1.f, morpher_, pencil
    );

    interps[0] = 1.f;
    pencil.set_global_value(interps);
    pencil.select_material(pencil_mat);
    pencil.set_wrap(wrap_pencil);
    pencil.set_increment(pencil_incr);
}

void MainWindow::update() {
    if(gui_on) {
        gui();
    }
    glViewport(0, 0, width_, height_);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    render_view_->draw();
    editor_view_->draw();
}

static std::string next_screenshot_filename(){
    static int next_index = 0;
    const auto& make_filename = [](int index) {
        return "screenshot_" + std::to_string(index) + ".png";
    };
    std::string filename;
    do {
        filename = make_filename(next_index);
        next_index++;
    } while(std::filesystem::exists(filename));
    return filename;
}

static void save_screenshot(
    const std::filesystem::path& path,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height
) {
    GLsizei nr_channels = 4;
    GLsizei stride = nr_channels * width;
    stride += (stride % 4) ? (4 - stride % 4) : 0;
    GLsizei buffer_size = stride * height;
    std::vector<char> buffer(buffer_size);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_FRONT);
    glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, buffer.data());
    stbi_flip_vertically_on_write(true);
    stbi_write_png(path.string().c_str(), width, height, nr_channels, buffer.data(), stride);
    stbi_flip_vertically_on_write(false);
    std::cout << "Saved screenshot in " << path << std::endl;
}

void MainWindow::on_key(unsigned int codepoint) {
    if(render_view_->focused()){
        render_view_->on_key(codepoint);
    } else if(editor_view_->focused()) {
        editor_view_->on_key(codepoint);
    }

    switch(codepoint){
    case 'a':
        render_view_->show_ssao = !render_view_->show_ssao;
        return;
    case 'q':
        render_view_->camera.reset_center();
        return;
    case 'r':
        morpher_.reload_shaders();
        editor_view_->reload_shaders();
        render_view_->reload_shaders();
        return;
    case 's': {
        const fs::path path(next_screenshot_filename());
        GLint x = 0, y = 0;
        GLsizei width = width_, height = height_;
        switch(screenshot_mode){
        case render:
            x = render_view_->x();
            y = render_view_->y();
            width = render_view_->width();
            height = render_view_->height();
            break;
        case texture:
            x = editor_view_->x();
            y = editor_view_->y();
            width = editor_view_->width();
            height = editor_view_->height();
            break;
        case full:
        default:
            break;
        }
        save_screenshot(path, x, y, width, height);
        return;
    }
    case 'w':
        render_view_->show_wireframe = !render_view_->show_wireframe;
        return;
    case 'g':
        gui_on = !gui_on;
        return;
    case 'c':
        editor_view_->pencil_shown = !editor_view_->pencil_shown;
        return;
    }
}

void MainWindow::on_mouse_button(int button, int action, int mods) {
    if(render_view_->focused()){
        render_view_->on_mouse_button(button, action, mods);
    } else if(editor_view_->focused()) {
        editor_view_->on_mouse_button(button, action, mods);
    }
}

void MainWindow::on_mouse_position(double xpos, double ypos) {
    if(render_view_->is_in(xpos, ypos)) {
        render_view_->focused(true);
        editor_view_->focused(false);
        render_view_->on_mouse_position(xpos, ypos);
    } else if(editor_view_->is_in(xpos, ypos)) {
        render_view_->focused(false);
        editor_view_->focused(true);
        editor_view_->on_mouse_position(xpos, ypos);
    } else {
        render_view_->focused(false);
        editor_view_->focused(false);
    }
}

void MainWindow::on_scroll(double xoffset, double yoffset) {
    if(render_view_->focused()){
        render_view_->on_scroll(xoffset, yoffset);
    } else if(editor_view_->focused()) {
        editor_view_->on_scroll(xoffset, yoffset);
    }
}

void MainWindow::on_window_resize(int width, int height) {
    Window::on_window_resize(width, height);
    render_view_->on_parent_window_resize();
    editor_view_->on_parent_window_resize();
}


void MainWindow::gui() {
    ImGui::Begin("Morpher");
    
    ImGui::SeparatorText("Interpolate");

    ImGui::Checkbox("Linear", &use_linear);
    morpher_["useLinear"] = use_linear;

    Pencil& pencil = editor_view_->pencil;

    for(int i = 0; i < morpher_.num_materials(); i++){
        const std::string& id = morpher_.material_name(i);
        if(ImGui::SliderFloat(id.c_str(), &interps[i], 0.0f, 1.0f, "%.3f")) {
            remap01(interps, i, 1e-3f, 10);
            pencil.set_global_value(interps);
        }
    }
    
    ImGui::Text("Pencil:");
    for(int i = 0; i < morpher_.num_materials(); i++){
        std::string id = "add " + morpher_.material_name(i);
        ImGui::RadioButton(id.c_str(), &pencil_mat, i);
    }
    pencil.select_material(pencil_mat);

    ImGui::Spacing();

    if(ImGui::SliderFloat("Strength", &pencil_incr, Pencil::min_increment, Pencil::max_increment)) {
        pencil.set_increment(pencil_incr);
    }

    ImGui::Checkbox("Wrap", &wrap_pencil);
    pencil.set_wrap(wrap_pencil);

    ImGui::Spacing();

    ImGui::SeparatorText("Rendering");

    ImGui::RadioButton("Plane", (int*)&render_view_->current_mesh, Meshes::plane);
    ImGui::SameLine();
    ImGui::RadioButton("Sphere", (int*)&render_view_->current_mesh, Meshes::sphere);

    ImGui::SliderInt("Tesselation", &tess_level, 2, 64);
    morpher_["tessLevel"] = tess_level;

    ImGui::SliderFloat("Height scale", &render_view_->hf_scale, 0.f, 2.f);

    ImGui::Text("Background:");
    ImGui::RadioButton("Sky", (int*)&render_view_->bg_selection, Background::sky);
    ImGui::SameLine();
    ImGui::RadioButton("Transparent", (int*)&render_view_->bg_selection, Background::transparent);

    ImGui::Text("Display texture:");

    ImVec2 pos = ImGui::GetCursorPos();
    float h = 25.f;
    int* texture_shown = &editor_view_->current_shown;
    ImGui::RadioButton("color", texture_shown, 0);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h));
    ImGui::RadioButton("gaussian", texture_shown, 1);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*2.f));
    ImGui::RadioButton("height", texture_shown, 2);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*3.f));
    ImGui::RadioButton("metallic", texture_shown, 3);

    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y));
    ImGui::RadioButton("normal", texture_shown, 4);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h));
    ImGui::RadioButton("roughness", texture_shown, 5);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h*2.f));
    ImGui::RadioButton("mask", texture_shown, 6);

    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*4.f));

    ImGui::SeparatorText("Screenshot options");
    ImGui::RadioButton("Full window", (int*)&screenshot_mode, full);
    ImGui::RadioButton("Render side", (int*)&screenshot_mode, render);
    ImGui::RadioButton("Texture side", (int*)&screenshot_mode, texture);


    ImGui::End();
}

