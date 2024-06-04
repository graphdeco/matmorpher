#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "Window.hpp"
#include "View.hpp"

#include <iostream>
#include <filesystem>

#define STBI_MSC_SECURE_CRT
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


Window::Window(GLFWwindow* handle)
: handle_(handle), frame_count_(0),
    bg_r_(0.f), bg_g_(0.f), bg_b_(0.f), bg_a_(0.f)
{
    glfwGetFramebufferSize(handle_, &width_, &height_);
}

float Window::aspect() const {
    return (float)(width_) / (float)(height_);
}

void Window::update(){
    gui();
    ImGui::Render();
    glViewport(0, 0, width_, height_);
    glClearColor(bg_r_, bg_g_, bg_b_, bg_a_);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw();
    for(const auto& view : views_)
        view->draw();
    frame_count_++;
}

void Window::set_background(
    GLfloat r, GLfloat g, GLfloat b, GLfloat a
) {
    bg_r_ = r;
    bg_g_ = g;
    bg_b_ = b;
    bg_a_ = a;
}

void Window::on_key(unsigned int codepoint) {
    for(const auto& view: views_)
        view->handle_key(codepoint);
}

void Window::on_mouse_button(int button, int action, int mods) {
    for(const auto& view: views_)
        view->handle_mouse_button(button, action, mods);
}

void Window::on_mouse_position(double xpos, double ypos) {
    for(const auto& view: views_) {
        view->try_focus(xpos, ypos);
        view->handle_mouse_position(xpos, ypos);
    }
}

void Window::on_scroll(double xoffset, double yoffset) {
    for(const auto& view: views_)
        view->handle_scroll(xoffset, yoffset);
}

void Window::on_window_resize(int width, int height) {
    width_ = width;
    height_ = height;
    for(const auto& view: views_)
        view->on_parent_window_resize();
}

void Window::save_screenshot(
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

