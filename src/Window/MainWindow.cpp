#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include <iostream>
#include <sstream>
#include <optional>
#include <filesystem>
#include <glm/glm.hpp>
#include <functional>

#include "MainWindow.h"
#include "Utils/HeightFactor.h"
#include "Utils/MathUtils.h"
#include "RenderView.h"
#include "EditorView.h"
#include "Utils/MathUtils.h"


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

MainWindow::MainWindow(GLFWwindow* handle, Morpher& morpher)
: Window(handle),
    morpher_(morpher),
    interp_values_(morpher.num_materials(), 0.f)
{
    auto editor = std::make_shared<EditorView>(this, 0.5f, 0.f, 0.5f, 1.f, morpher_);
    auto render = std::make_shared<RenderView>(this, 0.f, 0.f, 0.5f, 1.f, morpher_, editor->pencil());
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
        std::cout << "Taking a screenshot: TODO" << std::endl;
        // const std::string name = getNextScreenshotFilename();
        // switch(screenshotMode_){
        //     case full:
        //         saveScreenshot(name);
        //         break;
        //     case render:
        //         saveScreenshot(name, 0, 0, renderView_.width(), renderView_.height());
        //         break;
        //     case texture:
        //         int x = editorView_.x();
        //         int y = editorView_.y();
        //         saveScreenshot(name, x, y, editorView_.width(), editorView_.height());
        //         break;
        // }
        // std::cout << "Saved screenshot in " << name << std::endl;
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

    ImGui::Begin("Morpher");
    
    ImGui::SeparatorText("Interpolate");

    static bool use_linear;
    ImGui::Checkbox("Linear", &use_linear);
    morpher_["useLinear"] = use_linear;

    Pencil& pencil = editor_view().pencil();

    for(int i = 0; i < morpher_.num_materials(); i++){
        std::string id = morpher_.material(i).name();
        if(ImGui::SliderFloat(id.c_str(), &interp_values_[i], 0.0f, 1.0f, "%.3f")) {
            remapValues(interp_values_, i, 0.f, 1.f, 1.f, 1e-3f, 10);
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

    // ImGui::SeparatorText("Screenshot options");
    // ImGui::RadioButton("Full window", &screenshotMode_, full);
    // ImGui::RadioButton("Render side", &screenshotMode_, render);
    // ImGui::RadioButton("Texture side", &screenshotMode_, texture);

    ImGui::End();
}


// MainWindow::MainWindow(GLFWwindow* handle, Morpher& morpher)
// : WindowWithGUI(handle), morpher_(morpher),
//   renderView_(this, 0.f,  0.f, 0.5f, 1.f, morpher_),
//   editorView_(this, 0.5f, 0.f, 0.5f, 1.f, morpher_),
//   interpValues_(morpher_.numMaterials(), 0.f)
// {

// }

// void MainWindow::init() {
//     WindowWithGUI::init();

//     morpher_.renderer().setInt("tessLevel", 16);

//     glClearColor(0.55f, 0.62f, 0.72f, 1.);

//     interpValues_[0] = 1.f;
//     updateInterpolationValue(0);

//     toggles_["wireframe"] = {'w', false, [&](bool toggled) {
//         renderView_.showWireframe(toggled);
//     }};
//     toggles_["gui"] = {'g', true, std::nullopt};
//     toggles_["circle"] = {'c', true, [&](bool toggled){
//         editorView_.showPencilRadius(toggled);
//     }};
//     toggles_["circle"].callback();
// }

// static std::string getNextScreenshotFilename(){
//     static int nextIndex = 0;
//     const auto& getFilename = [&]() {
//         return "screenshot_" + std::to_string(nextIndex) + ".png";
//     };
//     std::string filename;
//     do {
//         filename = getFilename();
//         nextIndex++;
//     } while(std::filesystem::exists(filename));
//     return filename;
// }

// void MainWindow::onKey(unsigned int codepoint) {
//     static int nextScreenshot = 0;

//     if(ImGui::GetIO().WantCaptureKeyboard)
//         return;
    
//     switch(codepoint){
//     case 'q':
//         renderView_.camera().resetCenter();
//         return;
//     case 'r':
//         std::cout << "Reloading shaders" << std::endl;
//         morpher_.reloadShaders();
//         editorView_.reloadShaders();
//         toggles_["circle"].callback();
//         return;
//     case 's':
//         const std::string name = getNextScreenshotFilename();
//         switch(screenshotMode_){
//             case full:
//                 saveScreenshot(name);
//                 break;
//             case render:
//                 saveScreenshot(name, 0, 0, renderView_.width(), renderView_.height());
//                 break;
//             case texture:
//                 int x = editorView_.x();
//                 int y = editorView_.y();
//                 saveScreenshot(name, x, y, editorView_.width(), editorView_.height());
//                 break;
//         }
//         std::cout << "Saved screenshot in " << name << std::endl;
//         return;
//     }

//     for(auto &[_, toggle] : toggles_) {
//         if(toggle.key == codepoint) {
//             toggle.toggle();
//             break;
//         }
//     }
// }

// void MainWindow::onMouseButton(int button, int action, int mods) {
//     if(toggled("gui") && ImGui::GetIO().WantCaptureMouse)
//         return;
    
//     renderView_.handleMouseButton(button, action, mods);
//     editorView_.handleMouseButton(button, action, mods);
// }

// void MainWindow::onMousePosition(double xpos, double ypos) {
//     mouseX_ = xpos;
//     mouseY_ = ypos;
//     renderView_.tryFocus(mouseX_, mouseY_);
//     editorView_.tryFocus(mouseX_, mouseY_);
//     renderView_.handleMousePosition(mouseX_, mouseY_);
//     editorView_.handleMousePosition(mouseX_, mouseY_);
// }

// void MainWindow::onScroll(double xoffset, double yoffset) {
//     renderView_.handleScroll(xoffset, yoffset);
//     editorView_.handleScroll(xoffset, yoffset);
// }

// void MainWindow::draw() {
//     morpher_.update(editorView_.pencil().texture());
//     renderView_.draw(editorView_.pencil().texture());
//     editorView_.draw();
// }

// void MainWindow::updateInterpolationValue(unsigned int i){
//     remapValues(interpValues_, i, 0.f, 1.f, 1.f, 1e-3f, 10);
//     Pencil& pencil = editorView_.pencil();
//     pencil.setGlobalValue(interpValues_);
// }

// void MainWindow::gui() {
//     if(!toggled("gui"))
//         return;
        
//     ImGui_ImplOpenGL3_NewFrame();
//     ImGui_ImplGlfw_NewFrame();
//     ImGui::NewFrame();

//     // render your GUI
//     ImGui::Begin("Morpher");

//     Pencil& pencil = editorView_.pencil();
    
//     ImGui::SeparatorText("Interpolate");

//     static bool useLinear;
//     ImGui::Checkbox("Linear", &useLinear);
//     morpher_.renderer().setBool("useLinear", useLinear);

//     for(int i = 0; i < morpher_.numMaterials(); i++){
//         std::string id = morpher_.material(i).name();
//         if(ImGui::SliderFloat(id.c_str(), &interpValues_[i], 0.0f, 1.0f, "%.3f")) {
//             updateInterpolationValue(i);
//         }
//     }

//     ImGui::Text("Pencil:");
//     static int pencilMat = 1;
//     for(int i = 0; i < morpher_.numMaterials(); i++){
//         std::string id = "add " + morpher_.material(i).name();
//         ImGui::RadioButton(id.c_str(), &pencilMat, i);
//     }
//     pencil.setCurrentMaterial(pencilMat);

//     ImGui::Spacing();

//     static float pencilIncrement = 0.1f;
//     if(ImGui::SliderFloat("Strength", &pencilIncrement,
//         pencil.minIncrement(), pencil.maxIncrement())) {
//         pencil.setIncrement(pencilIncrement);
//     }

//     static bool wrapPencil = false;
//     ImGui::Checkbox("Wrap", &wrapPencil);
//     pencil.setWrap(wrapPencil);

//     ImGui::Spacing();

//     ImGui::SeparatorText("Rendering");

//     static int renderedMesh = 0;
//     ImGui::RadioButton("Plane", &renderedMesh, RenderView::RenderMesh::plane); ImGui::SameLine();
//     ImGui::RadioButton("Sphere", &renderedMesh, RenderView::RenderMesh::sphere);
//     renderView_.setRenderedMesh(static_cast<RenderView::RenderMesh>(renderedMesh));

//     static int tessLevel = 16;
//     ImGui::SliderInt("Tesselation", &tessLevel, 2, 64);
//     morpher_.renderer().setInt("tessLevel", tessLevel);

//     static float heightFactorScale = 1.f;
//     ImGui::SliderFloat("Height scale", &heightFactorScale, 0.f, 2.f);
//     morpher_.renderer().setFloat("heightFactorScale", heightFactorScale);

//     ImGui::Text("Display texture:");

//     static int textureShown = 0;

//     ImVec2 pos = ImGui::GetCursorPos();
//     float h = 25.f;
//     ImGui::RadioButton("color", &textureShown, 0);
//     ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h));
//     ImGui::RadioButton("gaussian", &textureShown, 1);
//     ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*2.f));
//     ImGui::RadioButton("height", &textureShown, 2);
//     ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*3.f));
//     ImGui::RadioButton("metallic", &textureShown, 3);

//     ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y));
//     ImGui::RadioButton("normal", &textureShown, 4);
//     ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h));
//     ImGui::RadioButton("roughness", &textureShown, 5);
//     ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h*2.f));
//     ImGui::RadioButton("mask", &textureShown, 6);
//     editorView_.setTextureShown(textureShown);

//     ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*4.f));

//     ImGui::SeparatorText("Screenshot options");
//     ImGui::RadioButton("Full window", &screenshotMode_, full);
//     ImGui::RadioButton("Render side", &screenshotMode_, render);
//     ImGui::RadioButton("Texture side", &screenshotMode_, texture);

//     ImGui::End();

//     // Render dear imgui into screen
//     ImGui::Render();
//     ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
// }
