#include <glad/glad.h>
#include <iostream>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <chrono>
#include <thread>
#include "CLI11.hpp"
#include <vector>
#include <filesystem>
#include <memory>

#include "Rendering/Debug.hpp"
#include "Window/Window.hpp"
#include "Window/MainWindow.hpp"
#include "Rendering/Material.hpp"
#include "Morphing/Morpher.hpp"
#include "Utils/Common.hpp"


static void error_callback(int error, const char* description) {
    std::cerr << description << std::endl;
}

static Window* window_ptr(GLFWwindow* window) {
    return static_cast<Window*>(glfwGetWindowUserPointer(window));
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    window_ptr(window)->on_window_resize(width, height);
}

static void key_callback(GLFWwindow* window, unsigned int codepoint) {
    ImGui_ImplGlfw_CharCallback(window, codepoint);
    if(ImGui::GetIO().WantCaptureKeyboard)
        return;
    window_ptr(window)->on_key(codepoint);
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    window_ptr(window)->on_mouse_button(button, action, mods);
}

static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    window_ptr(window)->on_mouse_position(xpos, ypos);
}

static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
    if(ImGui::GetIO().WantCaptureMouse)
        return;
    window_ptr(window)->on_scroll(xoffset, yoffset);
}


struct MaterialExistsValidator : public CLI::Validator {
    MaterialExistsValidator() {
        name_ = "MATERIAL_EXISTS";
        func_ = [](const std::string &name) {
            const auto path = Material::materials_base_path / name;
            if(!std::filesystem::exists(path)) {
                return "Folder " + path.string() + " not found";
            }
            return std::string();
        };
    }
};
const static MaterialExistsValidator MaterialExists;


int main(int argc, char **argv)
{
    CLI::App app{"MatMorpher 2"};

    std::string skyHDRMapPath;
    app.add_option("--sky", skyHDRMapPath, "Sky's HDR map")
        ->required();

    std::vector<std::string> materials;
    app.add_option("materials", materials, "List of materials")
        ->required()
        ->check(MaterialExists);

    CLI11_PARSE(app, argc, argv);

    if(materials.size() > Morpher::max_num_materials) {
        std::cerr << "Morpher doesn't support more than "
            << Morpher::max_num_materials
            << " materials" << std::endl;
        return -1;
    }
    if(materials.size() < 2) {
        std::cerr << "Morpher requires at least 2 materials"
            << std::endl;
        return -1;
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwSetErrorCallback(error_callback);

    // Require at least OpenGL 4.5
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_SAMPLES, 16);
    const int height = 600;
    const int width = 2*height;
    GLFWwindow* handle = glfwCreateWindow(width, height, "MatMorpher", NULL, NULL);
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

    enable_gl_debug();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    // Setup Platform/Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(handle, true);
    ImGui_ImplOpenGL3_Init("#version 450");
    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    { // ensure we destroy all GL related object before its terminated
    auto morpher = std::make_shared<Morpher>(materials, height, height);
    MainWindow main_window(handle, morpher, skyHDRMapPath);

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
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(handle);
        std::this_thread::sleep_for(frame_duration);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    }

    glfwDestroyWindow(handle);
    glfwTerminate();
    
    return 0;
}