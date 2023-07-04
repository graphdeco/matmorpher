#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Window.h"

class View {
private:
    bool focused_ = false;

protected:
    Window* window_;
    float x_, y_, w_, h_;
    
    virtual void onKey(unsigned int codepoint) {}
    virtual void onMouseButton(int button, int action, int mods) {}
    virtual void onMousePosition(double xpos, double ypos) {}
    virtual void onScroll(double xoffset, double yoffset) {}

public:
    View(Window* window, float x, float y, float w, float h);

    void tryFocus(double xpos, double ypos);
    float aspect() const;
    bool isIn(double xpos, double ypos) const;

    virtual void draw();

    void handleKey(unsigned int codepoint) {
        if(!focused_) return;
        onKey(codepoint);
    }

    void handleMouseButton(int button, int action, int mods) {
        if(!focused_) return;
        onMouseButton(button, action, mods);
    }

    void handleMousePosition(double xpos, double ypos) {
        if(!focused_) return;
        onMousePosition(xpos, ypos);
    }

    void handleScroll(double xoffset, double yoffset) {
        if(!focused_) return;
        onScroll(xoffset, yoffset);
    }

    int x() const { return static_cast<int>(x_ * window_->width()); }
    int y() const { return static_cast<int>(y_ * window_->height()); }
    int width() const { return static_cast<int>(w_ * window_->width()); }
    int height() const { return static_cast<int>(h_ * window_->height()); }
};