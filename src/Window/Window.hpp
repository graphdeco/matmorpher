#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>
#include <vector>
#include <functional>
#include <filesystem>


template<typename T>
using SPtr = std::shared_ptr<T>;


class Window {
public:
    Window(GLFWwindow* handle);

    GLFWwindow* handle() const { return handle_; }
    GLsizei width() const { return width_; }
    GLsizei height() const { return height_; }
    float aspect() const;

    virtual void update();

    virtual void on_key(unsigned int codepoint);
    virtual void on_mouse_button(int button, int action, int mods);
    virtual void on_mouse_position(double xpos, double ypos);
    virtual void on_scroll(double xoffset, double yoffset);
    virtual void on_window_resize(int width, int height);

    void save_screenshot(
        const std::filesystem::path& path,
        GLint x,
        GLint y,
        GLsizei width,
        GLsizei height
    );

protected:
    friend class View;

    GLFWwindow* handle_;
    GLsizei width_, height_;
    unsigned long long frame_count_;

    std::vector<SPtr<View>> views_;

    virtual void draw() {}
    virtual void gui() {}

    void apply_on_focused_view(std::function<void(View&)> fun);
};
