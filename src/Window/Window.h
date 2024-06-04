#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>
#include <vector>
#include <memory>

class View;

template<typename T>
using SPtr = std::shared_ptr<T>;

class Window {
public:
    Window(GLFWwindow* handle);

    GLFWwindow* handle() const { return handle_; }
    GLsizei width() const { return width_; }
    GLsizei height() const { return height_; }
    float aspect() const;
    void set_background(GLfloat r, GLfloat g, GLfloat b, GLfloat a);

    virtual void update();

    virtual void on_key(unsigned int codepoint);
    virtual void on_mouse_button(int button, int action, int mods);
    virtual void on_mouse_position(double xpos, double ypos);
    virtual void on_scroll(double xoffset, double yoffset);
    virtual void on_window_resize(int width, int height);

    // void saveScreenshot(const std::string filename,
    //                     int bottomLeftX, int bottomLeftY,
    //                     int width, int height) const;
    // void saveScreenshot(const std::string filename) const;

protected:
    GLFWwindow* handle_;
    GLsizei width_, height_;
    unsigned long long frame_count_;
    GLfloat bg_r_, bg_g_, bg_b_, bg_a_;

    std::vector<SPtr<View>> views_;

    virtual void draw() {}
    virtual void gui() {}
};
