#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "Window.hpp"
#include "View.hpp"

#include <iostream>
#include <filesystem>


Window::Window(GLFWwindow* handle)
: handle_(handle)
{
    glfwGetFramebufferSize(handle_, &width_, &height_);
}

float Window::aspect() const {
    return (float)(width_) / (float)(height_);
}

void Window::on_window_resize(int width, int height) {
    width_ = width;
    height_ = height;
}

