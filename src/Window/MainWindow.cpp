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

#include "MainWindow.hpp"
#include "Maths/Remap.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"


Toggle::Toggle(unsigned int key, bool default_state, OptFn callback_fn)
: key_(key), toggled_(default_state), on_change_(callback_fn)  {

}

Toggle::Toggle(unsigned int key, bool default_state)
: Toggle(key, default_state, std::nullopt) {

}

void Toggle::operator()() {
    toggled_ = !toggled_;
    callback();
}

void Toggle::callback() {
    if(!on_change_.has_value()) {
        return;
    }
    on_change_.value()(toggled_);
}


static const GLint default_tess_level = 16;

static const glm::vec4 sky_color(0.55f, 0.62f, 0.72f, 1.f);

const float MainWindow::gui_init_width = 0.25f;
const float MainWindow::view_width = (1.f - MainWindow::gui_init_width)/2.f;

MainWindow::MainWindow(GLFWwindow* handle, Morpher& morpher)
: Window(handle),
    morpher_(morpher),
    interp_values_(morpher.num_materials(), 0.f),
    screenshot_mode_(full)
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_CULL_FACE);

    set_background(sky_color.r, sky_color.g, sky_color.b, sky_color.a);
    
    auto editor = std::make_shared<EditorView>(
        this,
        view_width, 0.f, view_width, 1.f,
        morpher_
    );
    auto render = std::make_shared<RenderView>(
        this,
        0.f, 0.f, view_width, 1.f,
        morpher_,
        editor->pencil()
    );
    views_.push_back(editor);
    views_.push_back(render);

    toggles_.emplace("wireframe", Toggle('w', false,
    [this](bool toggled) {
        render_view().show_wireframe(toggled);
    }));
    toggles_.emplace("gui", Toggle('g', true));
    toggles_.emplace("circle", Toggle('c', true,
    [this](bool toggled) {
        editor_view().show_pencil_radius(toggled);
    }));
    toggles_.at("circle").callback();

    morpher_["tessLevel"] = default_tess_level;

    interp_values_[0] = 1.f;
    editor->pencil().set_global_value(interp_values_);
}

RenderView& MainWindow::render_view() const {
    return *dynamic_cast<RenderView*>(views_[1].get());
}

EditorView& MainWindow::editor_view() const {
    return *dynamic_cast<EditorView*>(views_[0].get());
}

bool MainWindow::toggled(const std::string& name) {
    return toggles_.at(name).toggled();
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

void MainWindow::on_key(unsigned int codepoint) {
    switch(codepoint){
    case 'q':
        render_view().camera().reset_center();
        return;
    case 'r':
        morpher_.reload_shaders();
        editor_view().reload_shaders();
        toggles_.at("circle").callback();
        return;
    case 's':
        const fs::path path(next_screenshot_filename());
        GLint x = 0, y = 0;
        GLsizei width = width_, height = height_;
        switch(screenshot_mode_){
        case render:
            x = render_view().x();
            y = render_view().y();
            width = render_view().width();
            height = render_view().height();
            break;
        case texture:
            x = editor_view().x();
            y = editor_view().y();
            width = editor_view().width();
            height = editor_view().height();
            break;
        case full:
        default:
            break;
        }
        save_screenshot(path, x, y, width, height);
        return;
    }

    for(auto &[_, toggle] : toggles_) {
        if(toggle.key() == codepoint) {
            toggle();
            break;
        }
    }

    Window::on_key(codepoint);
}


void MainWindow::gui() {
    if(!toggled("gui")) return;

    static bool set_gui_once = true;
    if(set_gui_once){
        float win_width = (float)width();
        float gui_x = (1.f - gui_init_width) * win_width;
        float gui_width = gui_init_width * win_width;
        ImGui::SetNextWindowPos(ImVec2(gui_x, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(gui_width, height()), ImGuiCond_Always);
        set_gui_once = false;
    }

    ImGui::Begin("Morpher");
    
    ImGui::SeparatorText("Interpolate");

    static bool use_linear;
    ImGui::Checkbox("Linear", &use_linear);
    morpher_["useLinear"] = use_linear;

    Pencil& pencil = editor_view().pencil();

    for(int i = 0; i < morpher_.num_materials(); i++){
        std::string id = morpher_.material(i).name();
        if(ImGui::SliderFloat(id.c_str(), &interp_values_[i], 0.0f, 1.0f, "%.3f")) {
            remap01(interp_values_, i, 1e-3f, 10);
            pencil.set_global_value(interp_values_);
        }
    }
    
    ImGui::Text("Pencil:");
    static int pencil_mat = 1;
    for(int i = 0; i < morpher_.num_materials(); i++){
        std::string id = "add " + morpher_.material(i).name();
        ImGui::RadioButton(id.c_str(), &pencil_mat, i);
    }
    pencil.select_material(pencil_mat);

    ImGui::Spacing();

    static float pencil_incr = 0.1f;
    if(ImGui::SliderFloat("Strength", &pencil_incr,
        pencil.min_increment(), pencil.max_increment())) {
        pencil.set_increment(pencil_incr);
    }

    static bool wrap_pencil = false;
    ImGui::Checkbox("Wrap", &wrap_pencil);
    pencil.set_wrap(wrap_pencil);

    ImGui::Spacing();

    ImGui::SeparatorText("Rendering");

    static int rendered_mesh = RenderView::Meshes::plane;
    ImGui::RadioButton("Plane", &rendered_mesh, RenderView::Meshes::plane); ImGui::SameLine();
    ImGui::RadioButton("Sphere", &rendered_mesh, RenderView::Meshes::sphere);
    render_view().select_mesh(static_cast<RenderView::Meshes>(rendered_mesh));

    static int tess_level = default_tess_level;
    ImGui::SliderInt("Tesselation", &tess_level, 2, 64);
    morpher_["tessLevel"] = tess_level;

    static float hf_scale = 1.f;
    ImGui::SliderFloat("Height scale", &hf_scale, 0.f, 2.f);
    morpher_["heightFactorScale"] = hf_scale;

    ImGui::Text("Background:");
    static int bg_color = 0;
    if(ImGui::RadioButton("Sky", &bg_color, 0)) {
        set_background(sky_color.r, sky_color.g, sky_color.b, sky_color.a);
    }
    ImGui::SameLine();
    if(ImGui::RadioButton("Transparent", &bg_color, 1)) {
        set_background(0.f, 0.f, 0.f, 0.f);
    }

    ImGui::Text("Display texture:");

    static int texture_shown = 0;

    ImVec2 pos = ImGui::GetCursorPos();
    float h = 25.f;
    ImGui::RadioButton("color", &texture_shown, 0);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h));
    ImGui::RadioButton("gaussian", &texture_shown, 1);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*2.f));
    ImGui::RadioButton("height", &texture_shown, 2);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*3.f));
    ImGui::RadioButton("metallic", &texture_shown, 3);

    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y));
    ImGui::RadioButton("normal", &texture_shown, 4);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h));
    ImGui::RadioButton("roughness", &texture_shown, 5);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h*2.f));
    ImGui::RadioButton("mask", &texture_shown, 6);
    editor_view().set_texture_shown(texture_shown);

    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*4.f));

    ImGui::SeparatorText("Screenshot options");
    ImGui::RadioButton("Full window", (int*)&screenshot_mode_, full);
    ImGui::RadioButton("Render side", (int*)&screenshot_mode_, render);
    ImGui::RadioButton("Texture side", (int*)&screenshot_mode_, texture);


    ImGui::End();
}

