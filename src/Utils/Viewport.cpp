#include <glad/glad.h>
#include <stack>

#include "Error.hpp"
#include "Rendering/FBO.hpp"

struct Viewport {
    GLint x;
    GLint y;
    GLsizei width;
    GLsizei height;
};

static std::stack<Viewport> viewports_stack;

void set_viewport(GLint x, GLint y, GLsizei width, GLsizei height) {
    Viewport current;
    glGetIntegerv(GL_VIEWPORT, (GLint*)&current);
    viewports_stack.push(current);
    glViewport(x, y, width, height);
}

void set_viewport(GLsizei width, GLsizei height) {
    set_viewport(0, 0, width, height);
}

void set_viewport(const FBO& fbo) {
    set_viewport(0, 0, fbo.width(), fbo.height());
}

void restore_viewport() {
    if(viewports_stack.empty()) {
        ERROR("No viewport to restore");
    }
    Viewport& previous = viewports_stack.top();
    glViewport(previous.x, previous.y, previous.width, previous.height);
    viewports_stack.pop();
}