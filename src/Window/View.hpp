#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Window.hpp"

class View {
public:
    View(Window* window, float x, float y, float w, float h);

    void try_focus(double xpos, double ypos);
    float aspect() const;
    bool is_in(double xpos, double ypos) const;

    void draw();

    void handle_key(unsigned int codepoint) {
        if(!focused_) return;
        on_key(codepoint);
    }

    void handle_mouse_button(int button, int action, int mods) {
        if(!focused_) return;
        on_mouse_button(button, action, mods);
    }

    void handle_mouse_position(double xpos, double ypos) {
        if(!focused_) return;
        on_mouse_position(xpos, ypos);
    }

    void handle_scroll(double xoffset, double yoffset) {
        if(!focused_) return;
        on_scroll(xoffset, yoffset);
    }

    GLint x() const { return (GLint)(x_ * window_->width()); }
    GLint y() const { return (GLint)(y_ * window_->height()); }
    GLsizei width() const { return (GLsizei)(w_ * window_->width()); }
    GLsizei height() const { return (GLsizei)(h_ * window_->height()); }

protected:
    Window* window_;
    float x_, y_, w_, h_;

    friend class Window;

    virtual void on_key(unsigned int codepoint) {}
    virtual void on_mouse_button(int button, int action, int mods) {}
    virtual void on_mouse_position(double xpos, double ypos) {}
    virtual void on_scroll(double xoffset, double yoffset) {}
    virtual void on_parent_window_resize() {}

    virtual void draw_view() {}

private:
    bool focused_ = false;
};