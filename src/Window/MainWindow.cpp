#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "MainWindow.h"
#include "Utils/HeightFactor.h"
#include <iostream>
#include <sstream>
#include <optional>
#include <filesystem>

MainWindow::MainWindow(GLFWwindow* handle, Morpher& morpher)
: WindowWithGUI(handle), morpher_(morpher),
  renderView_(this, 0.f,  0.f, 0.5f, 1.f, morpher_),
  editorView_(this, 0.5f, 0.f, 0.5f, 1.f, morpher_)
{

}

void MainWindow::init() {
    WindowWithGUI::init();

    toggles_["wireframe"] = {'w', false, [&](bool toggled) {
        renderView_.showWireframe(toggled);
    }};
    toggles_["gui"] = {'g', true, std::nullopt};

    editorView_.showPencilRadius(true);

    morpher_.renderer().setInt("tessLevel", 16);

    glClearColor(0.55f, 0.62f, 0.72f, 1.);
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
    
    static bool pencilRadiusShown = true;
    switch(codepoint){
    case 'c':
        pencilRadiusShown = !pencilRadiusShown;
        editorView_.showPencilRadius(pencilRadiusShown);
        return;
    case 'r':
        std::cout << "Reloading shaders" << std::endl;
        morpher_.reloadShaders();
        editorView_.reloadShaders();
        return;
    case 's':
        const std::string name = getNextScreenshotFilename();
        saveScreenshot(name);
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

void MainWindow::gui() {
    if(!toggled("gui"))
        return;
        
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // render your GUI
    ImGui::Begin("Morpher");

    Pencil& pencil = editorView_.pencil();
    
    ImGui::Text("Interpolate:");
    if(ImGui::SliderFloat("Global", &interpolation_, 0.0f, 1.0f)) {
        pencil.setGlobalValue(interpolation_);
    }
    
    ImGui::Text("Position fetch method:");
    static int warpMethod = 0;
    ImGui::RadioButton("Mesh warping", &warpMethod, 0); ImGui::SameLine();
    ImGui::RadioButton("Experimental", &warpMethod, 1);
    morpher_.renderer().setInt("warpMethod", warpMethod);

    ImGui::Text("Pencil:");

    static int pencilMat = 1;
    ImGui::RadioButton("Material 1", &pencilMat, 0); ImGui::SameLine();
    ImGui::RadioButton("Material 2", &pencilMat, 1);
    pencil.setCurrentMaterial(pencilMat);

    static float pencilIncrement = 0.1f;
    if(ImGui::SliderFloat("Strength", &pencilIncrement,
        pencil.minIncrement(), pencil.maxIncrement())) {
        pencil.setIncrement(pencilIncrement);
    }

    ImGui::Spacing();

    ImGui::Text("Rendering:");
    static int tessLevel = 16;
    ImGui::SliderInt("Tesselation", &tessLevel, 2, 64);
    morpher_.renderer().setInt("tessLevel", tessLevel);

    ImGui::Spacing();

    ImGui::Text("Display texture:");

    static int textureShown = 0;
    ImGui::RadioButton("color", &textureShown, 0); ImGui::SameLine();
    ImGui::RadioButton("gaussian", &textureShown, 1);
    ImGui::RadioButton("height", &textureShown, 2); ImGui::SameLine();
    ImGui::RadioButton("metallic", &textureShown, 3);
    ImGui::RadioButton("normal", &textureShown, 4); ImGui::SameLine();
    ImGui::RadioButton("roughness", &textureShown, 5);
    ImGui::RadioButton("warpmap", &textureShown, 6); ImGui::SameLine();
    ImGui::RadioButton("mask", &textureShown, 7);
    editorView_.setTextureShown(textureShown);

    /*ImVec2 size = ImGui::GetWindowSize();
    ImVec2 pos = ImGui::GetCursorPos();
    ImVec2 btnSize(size.x*0.5 - 8, 20);

    if(ImGui::Button("color", btnSize)) {
        matView_.setTextureShown(0);
    }
    ImGui::SetCursorPos(ImVec2(pos.x + btnSize.x + 4, pos.y));
    if(ImGui::Button("gaussian", btnSize)) {
        matView_.setTextureShown(1);
    }
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y + btnSize.y + 4));
    if(ImGui::Button("height", btnSize)) {
        matView_.setTextureShown(2);
    }
    ImGui::SetCursorPos(ImVec2(pos.x + btnSize.x + 4, pos.y + btnSize.y + 4));
    if(ImGui::Button("metallic", btnSize)) {
        matView_.setTextureShown(3);
    }
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y + 2*(btnSize.y + 4)));
    if(ImGui::Button("normal", btnSize)) {
        matView_.setTextureShown(4);
    }
    ImGui::SetCursorPos(ImVec2(pos.x + btnSize.x + 4, pos.y + 2*(btnSize.y + 4)));
    if(ImGui::Button("roughness", btnSize)) {
        matView_.setTextureShown(5); 
    }
    ImGui::SetCursorPos(ImVec2(pos.x, pos.y + 3*(btnSize.y + 4)));
    if(ImGui::Button("warpmap", btnSize)) {
        matView_.setTextureShown(6);
    }
    ImGui::SetCursorPos(ImVec2(pos.x + btnSize.x + 4, pos.y + 3*(btnSize.y + 4)));
    if(ImGui::Button("mask", btnSize)) {
        matView_.setTextureShown(7);
    }*/

    ImGui::End();

    // Render dear imgui into screen
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
