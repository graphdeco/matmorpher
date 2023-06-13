#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "Window.h"
#include <iostream>

void Window::init() {
}

void Window::draw() {
}

void Window::setViewport(float x, float y, float w, float h) {
    GLint xi = static_cast<GLint>(x * width_);
    GLint yi = static_cast<GLint>(y * height_);
    GLint wi = static_cast<GLint>(w * width_);
    GLint hi = static_cast<GLint>(h * height_);
    glViewport(xi, yi, wi, hi);
}

void Window::update(){
    frameCount_++;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw();
}

void WindowWithGUI::init() {
    Window::init();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    // Setup Platform/Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(handle_, true);
    ImGui_ImplOpenGL3_Init("#version 450");
    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
}

void WindowWithGUI::update() {
    frameCount_++;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw();
    gui();
}