#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "Window.h"
#include <iostream>

#define STBI_MSC_SECURE_CRT
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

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

void Window::saveScreenshot(const std::string filename,
                        int bottomLeftX, int bottomLeftY,
                        int width, int height) const
{
    GLsizei nrChannels = 3;
    GLsizei stride = nrChannels * width;
    stride += (stride % 4) ? (4 - stride % 4) : 0;
    GLsizei bufferSize = stride * height;
    std::vector<char> buffer(bufferSize);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_FRONT);
    glReadPixels(bottomLeftX, bottomLeftY, width, height, GL_RGB, GL_UNSIGNED_BYTE, buffer.data());
    stbi_flip_vertically_on_write(true);
    stbi_write_png(filename.c_str(), width, height, nrChannels, buffer.data(), stride);
}

void Window::saveScreenshot(const std::string filename) const {
    int width, height;
    glfwGetFramebufferSize(handle_, &width, &height);
    saveScreenshot(filename, 0, 0, width, height);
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