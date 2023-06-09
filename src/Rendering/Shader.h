#pragma once

#include <glad/glad.h>
#include <string>

class Shader {
private:
    GLuint id_;
    GLuint type_;
public:
    Shader(const std::string path, GLuint type);
    ~Shader();
    GLuint id() const { return id_; }
    GLuint type() const {return type_; }
};