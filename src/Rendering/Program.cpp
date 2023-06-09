#include "Program.h"
#include <iostream>

#define DEBUG

Program::Program() : onReload(std::nullopt) {
    id_ = glCreateProgram();
    #ifdef DEBUG
    std::cout << "Created program " << id_ << std::endl;
    #endif
}

Program::~Program() {
    glDeleteProgram(id_);
    #ifdef DEBUG
    std::cout << "Deleted program " << id_ << std::endl;
    #endif
}

void Program::link() {
    for(const ShaderInfo& info : shaderInfos_) {
        Shader shader(info.path, info.type);
        glAttachShader(id_, shader.id());
    }

    glLinkProgram(id_);

    int success;
    glGetProgramiv(id_, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(id_, 512, NULL, infoLog);
        std::cerr << "ERROR::PROGRAM::LINKING_FAILED\n"
            << infoLog << std::endl;
        throw std::runtime_error("Failed to link shader program");
    }

    if(onReload.has_value()){
        onReload.value()();
    }
}

void Program::addShader(const std::string path, GLuint type){
    shaderInfos_.push_back({path, type});
}

void Program::reloadShaders(){
    glDeleteProgram(id_);
    #ifdef DEBUG
    std::cout << "Deleted program " << id_ << std::endl;
    #endif
    id_ = glCreateProgram();
    #ifdef DEBUG
    std::cout << "Created program " << id_ << std::endl;
    #endif
    link();
}

void Program::use() const {
    glUseProgram(id_);
}