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
: handle_(handle), frame_count_(0)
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
    draw();
    for(auto& view : views_) {
        view->draw();
    }

    frame_count_++;
}

void Window::apply_on_focused_view(std::function<void(View&)> fun) {
    for(auto& view: views_) {
        if(view->focused_) {
            fun(*view);
            return;
        }
    }
}

void Window::on_key(unsigned int codepoint) {
    apply_on_focused_view([codepoint](View& v){
        v.on_key(codepoint);
    });
}

void Window::on_mouse_button(int button, int action, int mods) {
    apply_on_focused_view([button, action, mods](View& v){
        v.on_mouse_button(button, action, mods);
    });
}

void Window::on_mouse_position(double xpos, double ypos) {
    for(auto& view: views_) {
        if(view->is_in(xpos, ypos)) {
            view->focused_ = true;
        } else {
            view->focused_ = false;
        }
    }
    apply_on_focused_view([xpos, ypos](View& v){
        v.on_mouse_position(xpos, ypos);
    });
}

void Window::on_scroll(double xoffset, double yoffset) {
    apply_on_focused_view([xoffset, yoffset](View& v){
        v.on_scroll(xoffset, yoffset);
    });
}

void Window::on_window_resize(int width, int height) {
    width_ = width;
    height_ = height;
    for(auto& view: views_) {
        view->on_parent_window_resize();
    }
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

