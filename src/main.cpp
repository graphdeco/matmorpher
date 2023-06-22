#include <glad/glad.h>
#include <iostream>
#include <GLFW/glfw3.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "Rendering/Program.h"
#include "Rendering/Mesh.h"
#include "Window/MainWindow.h"
#include <chrono>
#include <thread>


static void errorCallback(int error, const char* description)
{
    std::cerr << description << std::endl;
}

static void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->onWindowResize(width, height);
}

static void keyCallback(GLFWwindow* window, unsigned int codepoint) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->onKey(codepoint);
}

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->onMouseButton(button, action, mods);
}

static void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->onMousePosition(xpos, ypos);
}

static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    Window* w = (Window*)glfwGetWindowUserPointer(window);
    w->onScroll(xoffset, yoffset);
}

int main(int argc, char **argv)
{
    if(argc-1 < 2) {
        std::cerr << "Not enough arguments" << std::endl;
        return -1;
    }
    
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwSetErrorCallback(errorCallback);

    // Require at least OpenGL 4.5
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_SAMPLES, 16);
    GLFWwindow* handle = glfwCreateWindow(2*600, 600, "MatMorpher", NULL, NULL);
    if (!handle) {
        std::cerr << "Failed to open the main window" << std::endl;
        glfwTerminate();
        exit(-1);
    }

    glfwMakeContextCurrent(handle);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    std::vector<std::string> paths;
    for(int i = 1; i < argc; i++){
        paths.push_back(argv[i]);
    }
    Morpher morpher(paths);
    MainWindow mainWindow(handle, morpher);

    glfwSetWindowUserPointer(handle, &mainWindow);
    glfwSetFramebufferSizeCallback(handle, framebufferSizeCallback);
    glfwSetCharCallback(handle, keyCallback);
    glfwSetMouseButtonCallback(handle, mouseButtonCallback);
    glfwSetCursorPosCallback(handle, cursorPositionCallback);
    glfwSetScrollCallback(handle, scrollCallback);

    mainWindow.init();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    std::chrono::milliseconds frameDuration(8); // 125 fps
    while (!glfwWindowShouldClose(mainWindow.handle())) {
        glfwPollEvents();
        mainWindow.update();
        glfwSwapBuffers(handle);
        std::this_thread::sleep_for(frameDuration);
    }
    glfwDestroyWindow(mainWindow.handle());

    glfwTerminate();
    return 0;
}