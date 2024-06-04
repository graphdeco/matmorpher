#include "View.hpp"
#include <iostream>

View::View(Window* window, float x, float y, float w, float h)
: window_(window), x_(x), y_(y), w_(w), h_(h)
{

}

GLint View::x() const {
    return static_cast<GLint>(x_ * window_->width());
}

GLint View::y() const {
    return static_cast<GLint>(y_ * window_->height());
}

GLsizei View::width() const {
    return static_cast<GLsizei>(w_ * window_->width());
}

GLsizei View::height() const {
    return static_cast<GLsizei>(h_ * window_->height());
}

void View::draw() {
    glViewport(x(), y(), width(), height());
    draw_();
}

float View::aspect() const {
    float w = (float)width();
    float h = (float)height();
    return w / h;
}

bool View::is_in(double xpos, double ypos) const {
    xpos /= window_->width();
    ypos /= window_->height();
    ypos = 1.0 - ypos;
    return xpos >= x_ && xpos < x_ + w_ &&
            ypos >= y_ && ypos < y_ + h_;
}