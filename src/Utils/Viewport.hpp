#pragma once

#include <glad/glad.h>

#include "Rendering/FBO.hpp"

void set_viewport(GLint x, GLint y, GLsizei width, GLsizei height);
void set_viewport(GLsizei width, GLsizei height);
void set_viewport(const FBO& fbo);
void restore_viewport();