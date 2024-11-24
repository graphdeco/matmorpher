#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "imgui_stdlib.h"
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
#include "Utils/Sequencing.hpp"



MainWindow::MainWindow(GLFWwindow* handle, SPtr<Morpher> morpher, const fs::path& skyHDRMap)
: Window(handle),
    morpher_(morpher),
    interps(morpher->num_materials(), 0.f),
    screenshot_mode(ScreenshotMode::kFull),
    use_linear(false),
    gui_on(true),
    tess_level(16),
    show_texture_on_render(false),
    uv_scaling(1.f),
    current_sequence_step_(-1)
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    uv_offset[0] = 0.f;
    uv_offset[1] = 0.f;
    
    editor_view_ = std::make_shared<EditorView>(
        this, 0.5f, 0.f, 0.5f, 1.f, morpher_
    );

    render_view_ = std::make_shared<RenderView>(
        this, 0.f, 0.f, 0.5f, 1.f, morpher_,
        editor_view_->pencil,
        skyHDRMap
    );

    interps[0] = 1.f;
    editor_view_->pencil->set_global_value(interps);
}

void MainWindow::update() {
    if(gui_on && current_sequence_step_ < 0) {
        gui();
    }

    if (current_sequence_step_ >= 0) {
        const SequenceStep& step = sequence_[current_sequence_step_];
        for (int i = 0; i < interps.size(); i++) {
            interps[i] = step.interp_value(i);
        }
        editor_view_->pencil->set_global_value(interps);
    }

    glViewport(0, 0, width_, height_);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    editor_view_->draw();
    render_view_->draw();

    if (current_sequence_step_ >= 0) {
        const SequenceStep& step = sequence_[current_sequence_step_];
        save_screenshot(step.screenshot_name(), GL_BACK);
        current_sequence_step_++;
        if (current_sequence_step_ == sequence_.size()) {
            current_sequence_step_ = -1;
        }
    }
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

void MainWindow::save_screenshot(const std::filesystem::path& path, GLenum src_buf) {
    GLint x = 0, y = 0;
    GLsizei width = width_, height = height_;
    switch(screenshot_mode){
    case ScreenshotMode::kRender:
        x = render_view_->x();
        y = render_view_->y();
        width = render_view_->width();
        height = render_view_->height();
        break;
    case ScreenshotMode::kTexture:
        x = editor_view_->x();
        y = editor_view_->y();
        width = editor_view_->width();
        height = editor_view_->height();
        break;
    case ScreenshotMode::kFull:
    default:
        break;
    }

    GLsizei nr_channels = 4;
    GLsizei stride = nr_channels * width;
    stride += (stride % 4) ? (4 - stride % 4) : 0;
    GLsizei buffer_size = stride * height;
    std::vector<char> buffer(buffer_size);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(src_buf);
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
        Program::reload_active_programs();
        return;
    case 's':
        save_screenshot(next_screenshot_filename(), GL_FRONT);
        return;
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
    using Meshes = RenderView::Meshes;
    using Background = RenderView::Background;

    Morpher& morpher = *morpher_;
    Pencil& pencil = *editor_view_->pencil;

    ImGui::Begin("Morpher");
    
    ImGui::SeparatorText("Interpolate");

    ImGui::Checkbox("Linear", &use_linear);
    morpher["useLinear"] = use_linear;

    for(int i = 0; i < morpher.num_materials(); i++){
        const std::string& id = morpher.material_name(i);
        if(ImGui::SliderFloat(id.c_str(), &interps[i], 0.0f, 1.0f, "%.3f")) {
            remap01(interps, i, 1e-3f, 10);
            pencil.set_global_value(interps);
        }
    }
    
    ImGui::Text("Pencil:");
    for(int i = 0; i < morpher.num_materials(); i++){
        std::string id = "add " + morpher.material_name(i);
        ImGui::RadioButton(id.c_str(), &editor_view_->pencil_mat, i);
    }

    ImGui::Spacing();

    ImGui::SliderFloat("Strength",
        &editor_view_->pencil_incr, Pencil::min_increment, Pencil::max_increment);
    ImGui::Checkbox("Wrap", &editor_view_->wrap_pencil);

    ImGui::Spacing();

    ImGui::SeparatorText("Rendering");

    ImGui::RadioButton("Plane",
        (int*)&render_view_->current_mesh, (int)Meshes::kPlane);
    ImGui::SameLine();
    ImGui::RadioButton("Sphere",
        (int*)&render_view_->current_mesh, (int)Meshes::kSphere);

    ImGui::SliderInt("Tesselation", &tess_level, 2, 64);
    morpher["tessLevel"] = tess_level;

    ImGui::SliderFloat("Height scale", &render_view_->hf_scale, 0.f, 2.f);

    ImGui::SliderFloat("UV scale", &uv_scaling, 0.1f, 2.f);
    morpher["uvScaling"] = uv_scaling;
    ImGui::SliderFloat2("UV offset", uv_offset, -1.f, 1.f);
    morpher["uvOffset"] = glm::vec2(uv_offset[0], uv_offset[1]);

    ImGui::Text("Background:");
    ImGui::RadioButton("Sky",
        (int*)&render_view_->bg_selection, (int)Background::kSky);
    ImGui::SameLine();
    ImGui::RadioButton("Transparent",
        (int*)&render_view_->bg_selection, (int)Background::kTransparent);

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
    
    if(ImGui::Checkbox("Show on render", &show_texture_on_render));
    if(show_texture_on_render) {
        render_view_->texture_shown = *texture_shown;
    } else {
        render_view_->texture_shown = -1;
    }

    ImGui::SeparatorText("SSAO");
    ImGui::Checkbox("Enable SSAO", &render_view_->ssao_enabled);
    SSAO& ssao = render_view_->ssao;
    ImGui::SliderFloat("radius", &ssao.radius, 0.0f, 1.0f, "%.3f");
    ImGui::SliderFloat("bias", &ssao.bias, 0.0f, 0.1f, "%.5f");
    ImGui::SliderFloat("power", &ssao.power, 0.0f, 10.0f, "%.1f");


    ImGui::SeparatorText("Screenshot options");
    ImGui::RadioButton("Full window",
        (int*)&screenshot_mode, (int)ScreenshotMode::kFull);
    ImGui::RadioButton("Render side",
        (int*)&screenshot_mode, (int)ScreenshotMode::kRender);
    ImGui::RadioButton("Texture side",
        (int*)&screenshot_mode, (int)ScreenshotMode::kTexture);


    ImGui::SeparatorText("Automated screenshots");

    ImGui::InputText("Sequence file", &sequence_file_);
    if (ImGui::Button("Run sequence")) {
        if(parse_sequence(sequence_file_, sequence_)) {
            std::cout << "Parsed sequence, " << sequence_.size() << " steps" << std::endl;;
            bool valid_sequence = true;
            for(int i = 0; i < sequence_.size(); i++) {
                const SequenceStep& step = sequence_[i];
                if (step.num_values() != morpher_->num_materials()) {
                    std::cerr << "Invalid number of interpolation values at step "
                        << std::to_string(i) << std::endl;
                    valid_sequence = false;
                    break;
                }
            }
            if (sequence_.size() > 0 && valid_sequence) {
                current_sequence_step_ = 0;
                std::cout << "Starting screenshot sequence" << std::endl;
            }
        }
    }

    ImGui::End();
}

