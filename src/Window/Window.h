#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>
#include <vector>

class Window {
protected:
    GLFWwindow* handle_;
    int width_, height_;

    unsigned long long frameCount_;

    virtual void draw();

public:
    Window(GLFWwindow* handle)
    : handle_(handle), frameCount_(0) {
        glfwGetFramebufferSize(handle_, &width_, &height_);
        glViewport(0, 0, width_, height_);
    }

    GLFWwindow* handle() const { return handle_; }
    int width() const { return width_; }
    int height() const { return height_; }

    virtual void init();
    virtual void update();

    void onWindowResize(int width, int height) {
        width_  = width;
        height_ = height;
        glViewport(0, 0, width_, height_);
    }
    
    virtual void onKey(unsigned int codepoint) {}
    virtual void onMouseButton(int button, int action, int mods) {}
    virtual void onMousePosition(double xpos, double ypos) {}
    virtual void onScroll(double xoffset, double yoffset) {}

    void setViewport(float x, float y, float w, float h);

    void saveScreenshot(const std::string filename,
                        int bottomLeftX, int bottomLeftY,
                        int width, int height) const;
    void saveScreenshot(const std::string filename) const;
};


class WindowWithGUI : public Window {
protected:
    virtual void gui() {};

public:
    WindowWithGUI(GLFWwindow* handle) : Window(handle) {}

    virtual void init() override;
    virtual void update() override;
};