#pragma once

#include <glad/glad.h>
#include "Rendering/Program.hpp"
#include <string>

class ComputeShader : public Program {
private:
    int localX_, localY_, localZ_;
    int workgroupsX_, workgroupsY_, workgroupsZ_;
    bool configured_;

public:
    ComputeShader(const std::string path);
    void configure(int sizeX, int sizeY, int sizeZ);
    void dispatch() const;
    void dispatch(int workgroupX, int workgroupY, int workgroupZ) const;
};