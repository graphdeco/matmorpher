#include "View.h"
#include <iostream>

View::View(Window* window, float x, float y, float w, float h)
: window_(window), x_(x), y_(y), w_(w), h_(h)
{

}

void View::init() {
    
}

void View::draw() {
    window_->setViewport(x_, y_, w_, h_);
}

void View::tryFocus(double xpos, double ypos){
    focused_ = isIn(xpos, ypos);
}

float View::aspect() const {
    float w = static_cast<float>(w_ * window_->width());
    float h = static_cast<float>(h_ * window_->height());
    return w / h;
}

bool View::isIn(double xpos, double ypos) const {
    xpos /= window_->width();
    ypos /= window_->height();
    return xpos >= x_ && xpos < x_ + w_ &&
            ypos >= y_ && ypos < y_ + h_;
}