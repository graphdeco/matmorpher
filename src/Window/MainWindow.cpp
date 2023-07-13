#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "MainWindow.h"
#include "Utils/HeightFactor.h"
#include "Utils/MathUtils.h"
#include <iostream>
#include <sstream>
#include <optional>
#include <filesystem>

MainWindow::MainWindow(GLFWwindow* handle, Morpher& morpher)
: WindowWithGUI(handle), morpher_(morpher),
  renderView_(this, 0.f,  0.f, 0.5f, 1.f, morpher_),
  editorView_(this, 0.5f, 0.f, 0.5f, 1.f, morpher_),
  interpValues_(morpher_.numMaterials(), 0.f)
{

}

void MainWindow::init() {
    WindowWithGUI::init();

    morpher_.renderer().setInt("tessLevel", 16);

    glClearColor(0.55f, 0.62f, 0.72f, 1.);

    interpValues_[0] = 1.f;
    updateInterpolationValue(0);

    toggles_["wireframe"] = {'w', false, [&](bool toggled) {
        renderView_.showWireframe(toggled);
    }};
    toggles_["gui"] = {'g', true, std::nullopt};
    toggles_["circle"] = {'c', true, [&](bool toggled){
        editorView_.showPencilRadius(toggled);
    }};
    toggles_["circle"].callback();
}

static std::string getNextScreenshotFilename(){
    static int nextIndex = 0;
    const auto& getFilename = [&]() {
        return "screenshot_" + std::to_string(nextIndex) + ".png";
    };
    std::string filename;
    do {
        filename = getFilename();
        nextIndex++;
    } while(std::filesystem::exists(filename));
    return filename;
}

void MainWindow::onKey(unsigned int codepoint) {
    static int nextScreenshot = 0;

    if(ImGui::GetIO().WantCaptureKeyboard)
        return;
    
    switch(codepoint){
    case 'q':
        renderView_.camera().resetCenter();
        return;
    case 'r':
        std::cout << "Reloading shaders" << std::endl;
        morpher_.reloadShaders();
        editorView_.reloadShaders();
        toggles_["circle"].callback();
        return;
    case 's':
        const std::string name = getNextScreenshotFilename();
        switch(screenshotMode_){
            case full:
                saveScreenshot(name);
                break;
            case render:
                saveScreenshot(name, 0, 0, renderView_.width(), renderView_.height());
                break;
            case texture:
                int x = editorView_.x();
                int y = editorView_.y();
                saveScreenshot(name, x, y, editorView_.width(), editorView_.height());
                break;
        }
        std::cout << "Saved screenshot in " << name << std::endl;
        return;
    }

    for(auto &[_, toggle] : toggles_) {
        if(toggle.key == codepoint) {
            toggle.toggle();
            break;
        }
    }
}

void MainWindow::onMouseButton(int button, int action, int mods) {
    if(toggled("gui") && ImGui::GetIO().WantCaptureMouse)
        return;
    
    renderView_.handleMouseButton(button, action, mods);
    editorView_.handleMouseButton(button, action, mods);
}

void MainWindow::onMousePosition(double xpos, double ypos) {
    mouseX_ = xpos;
    mouseY_ = ypos;
    renderView_.tryFocus(mouseX_, mouseY_);
    editorView_.tryFocus(mouseX_, mouseY_);
    renderView_.handleMousePosition(mouseX_, mouseY_);
    editorView_.handleMousePosition(mouseX_, mouseY_);
}

void MainWindow::onScroll(double xoffset, double yoffset) {
    renderView_.handleScroll(xoffset, yoffset);
    editorView_.handleScroll(xoffset, yoffset);
}

void MainWindow::draw() {
    morpher_.update(editorView_.pencil().texture());
    renderView_.draw(editorView_.pencil().texture());
    editorView_.draw();
}

void MainWindow::updateInterpolationValue(unsigned int i){
    remapValues(interpValues_, i, 0.f, 1.f, 1.f, 1e-3f, 10);
    Pencil& pencil = editorView_.pencil();
    pencil.setGlobalValue(interpValues_);
}

void MainWindow::gui() {
    if(!toggled("gui"))
        return;
        
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // render your GUI
    ImGui::Begin("Morpher");

    Pencil& pencil = editorView_.pencil();
    
    ImGui::SeparatorText("Interpolate");

    static bool useLinear;
    ImGui::Checkbox("Linear", &useLinear);
    morpher_.renderer().setBool("useLinear", useLinear);

    for(int i = 0; i < morpher_.numMaterials(); i++){
        std::string id = morpher_.material(i).path();
        if(ImGui::SliderFloat(id.c_str(), &interpValues_[i], 0.0f, 1.0f, "%.3f")) {
            updateInterpolationValue(i);
        }
    }

    ImGui::Text("Pencil:");
    static int pencilMat = 1;
    for(int i = 0; i < morpher_.numMaterials(); i++){
        std::string id = "add " + morpher_.material(i).path();
        ImGui::RadioButton(id.c_str(), &pencilMat, i);
    }
    pencil.setCurrentMaterial(pencilMat);

    ImGui::Spacing();

    static float pencilIncrement = 0.1f;
    if(ImGui::SliderFloat("Strength", &pencilIncrement,
        pencil.minIncrement(), pencil.maxIncrement())) {
        pencil.setIncrement(pencilIncrement);
    }

    static bool wrapPencil = false;
    ImGui::Checkbox("Wrap", &wrapPencil);
    pencil.setWrap(wrapPencil);

    ImGui::Spacing();

    ImGui::SeparatorText("Rendering");

    static int renderedMesh = 0;
    ImGui::RadioButton("Plane", &renderedMesh, RenderView::RenderMesh::plane); ImGui::SameLine();
    ImGui::RadioButton("Sphere", &renderedMesh, RenderView::RenderMesh::sphere);
    renderView_.setRenderedMesh(static_cast<RenderView::RenderMesh>(renderedMesh));

    static int tessLevel = 16;
    ImGui::SliderInt("Tesselation", &tessLevel, 2, 64);
    morpher_.renderer().setInt("tessLevel", tessLevel);

    static float heightFactorScale = 1.f;
    ImGui::SliderFloat("Height scale", &heightFactorScale, 0.f, 2.f);
    morpher_.renderer().setFloat("heightFactorScale", heightFactorScale);

    ImGui::Text("Display texture:");

    static int textureShown = 0;

    ImVec2 pos = ImGui::GetCursorPos();
    float h = 25.f;
    ImGui::RadioButton("color", &textureShown, 0);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h));
    ImGui::RadioButton("gaussian", &textureShown, 1);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*2.f));
    ImGui::RadioButton("height", &textureShown, 2);
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*3.f));
    ImGui::RadioButton("metallic", &textureShown, 3);

    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y));
    ImGui::RadioButton("normal", &textureShown, 4);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h));
    ImGui::RadioButton("roughness", &textureShown, 5);
    ImGui::SetCursorPos(ImVec2(pos.x + 100.f, pos.y+h*2.f));
    ImGui::RadioButton("mask", &textureShown, 6);
    editorView_.setTextureShown(textureShown);

    ImGui::SetCursorPos(ImVec2(pos.x, pos.y+h*4.f));

    ImGui::SeparatorText("Screenshot options");
    ImGui::RadioButton("Full window", &screenshotMode_, full);
    ImGui::RadioButton("Render side", &screenshotMode_, render);
    ImGui::RadioButton("Texture side", &screenshotMode_, texture);

    ImGui::End();

    // Render dear imgui into screen
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
