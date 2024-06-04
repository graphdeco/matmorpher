#include "View.hpp"
#include <iostream>

View::View(Window* window, float x, float y, float w, float h)
: window_(window), x_(x), y_(y), w_(w), h_(h)
{

}

void View::draw() {
    glViewport(x(), y(), width(), height());
    draw_view();
}

void View::try_focus(double xpos, double ypos){
    focused_ = is_in(xpos, ypos);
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