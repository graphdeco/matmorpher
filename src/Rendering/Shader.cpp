#include <glad/glad.h>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <map>
#include "Shader.h"

#define DEBUG

static std::map<GLuint, std::string> type2name = {
    {GL_VERTEX_SHADER, "VERTEX_SHADER"},
    {GL_FRAGMENT_SHADER, "FRAGMENT_SHADER"},
    {GL_TESS_CONTROL_SHADER, "TESS_CONTROL_SHADER"},
    {GL_TESS_EVALUATION_SHADER, "TESS_EVALUATION_SHADER"},
    {GL_GEOMETRY_SHADER, "GEOMETRY_SHADER"},
    {GL_COMPUTE_SHADER, "COMPUTE_SHADER"},
};

Shader::Shader(const std::string path, GLuint type) : type_(type) {
    std::ifstream file(path);
    if(file.fail()) {
        std::cerr << "Failed to open shader file " << path << std::endl;
        return;
    }
    std::stringstream stream;
    stream << file.rdbuf();
    std::string source = stream.str();
    const char* c_str = source.c_str();
    
    id_ = glCreateShader(type_);
    glShaderSource(id_, 1, &c_str, NULL);
    glCompileShader(id_);
    
    int success;
    glGetShaderiv(id_, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(id_, 512, NULL, infoLog);
        
        std::string& name = type2name[type_];
        std::cout << "ERROR::SHADER::" << name << "::COMPILATION_FAILED" << std::endl
                << infoLog << std::endl;
    }
    #ifdef DEBUG
    else {
        std::cout << "Loaded shader " << id_ << " from " << path << std::endl;
    }
    #endif
}

Shader::~Shader() {
    #ifdef DEBUG
    std::cout << "Deleted shader " << id_ << std::endl;
    #endif
    glDeleteShader(id_);
}