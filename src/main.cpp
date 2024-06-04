#include <glad/glad.h>
#include <iostream>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "Rendering/Program.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/Material.hpp"
#include "Rendering/Debug.hpp"
#include "Window/Window.hpp"
#include "Window/MainWindow.hpp"
#include "Utils/Morpher.hpp"
#include <chrono>
#include <thread>


static void error_callback(int error, const char* description) {
    std::cerr << description << std::endl;
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->on_window_resize(width, height);
}

static void key_callback(GLFWwindow* window, unsigned int codepoint) {
    ImGui_ImplGlfw_CharCallback(window, codepoint);
    if(ImGui::GetIO().WantCaptureKeyboard)
        return;
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->on_key(codepoint);
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->on_mouse_button(button, action, mods);
}

static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->on_mouse_position(xpos, ypos);
}

static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->on_scroll(xoffset, yoffset);
}

int main(int argc, char **argv)
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwSetErrorCallback(error_callback);

    // Require at least OpenGL 4.5
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_SAMPLES, 16);
    GLFWwindow* handle = glfwCreateWindow(2*600, 600, "MatMorpher", NULL, NULL);
    if (!handle) {
        std::cerr << "Failed to open the main window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(handle);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    enableGlDebug();
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    // Setup Platform/Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(handle, true);
    ImGui_ImplOpenGL3_Init("#version 450");
    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    Morpher morpher({"fish4K", "lumber4K", "medieval4K"});
    MainWindow main_window(handle, morpher);
    main_window.set_background(0.55f, 0.62f, 0.72f, 1.f);

    glfwSetWindowUserPointer(handle, &main_window);
    glfwSetFramebufferSizeCallback(handle, framebuffer_size_callback);
    glfwSetCharCallback(handle, key_callback);
    glfwSetMouseButtonCallback(handle, mouse_button_callback);
    glfwSetCursorPosCallback(handle, cursor_position_callback);
    glfwSetScrollCallback(handle, scroll_callback);

    std::chrono::milliseconds frame_duration(8); // 125 fps
    while (!glfwWindowShouldClose(handle)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        main_window.update();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(handle);
        std::this_thread::sleep_for(frame_duration);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(handle);
    glfwTerminate();
    
    return 0;
}