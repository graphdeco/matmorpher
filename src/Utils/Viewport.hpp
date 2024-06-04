#pragma once

#include <glad/glad.h>

void set_viewport(GLint x, GLint y, GLsizei width, GLsizei height);
void set_viewport(GLsizei width, GLsizei height);
void restore_viewport();