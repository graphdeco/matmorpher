#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Window.hpp"

class View {
public:
    View(Window* window, float x, float y, float w, float h);

    float aspect() const;
    bool is_in(double xpos, double ypos) const;
    virtual void draw() = 0;

    GLint x() const;
    GLint y() const;
    GLsizei width() const;
    GLsizei height() const;
    void focused(bool state) { focused_ = state; }
    bool focused() { return focused_; }

protected:
    friend class Window;

    Window* window_;
    float x_, y_, w_, h_;

    virtual void on_key(unsigned int codepoint) {}
    virtual void on_mouse_button(int button, int action, int mods) {}
    virtual void on_mouse_position(double xpos, double ypos) {}
    virtual void on_scroll(double xoffset, double yoffset) {}
    virtual void on_parent_window_resize() {}

private:
    bool focused_ = false;
};