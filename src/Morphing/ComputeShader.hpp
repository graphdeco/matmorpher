#pragma once

#include <glad/glad.h>
#include "Rendering/Program.hpp"
#include <string>

class ComputeShader : public Program {
public:
    ComputeShader(const std::string& path);
};