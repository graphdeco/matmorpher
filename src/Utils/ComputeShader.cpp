#include <iostream>
#include <set>
#include <glad/glad.h>

#include "ComputeShader.hpp"
#include "Maths/Utils.hpp"
#include "Utils/Error.hpp"

static GLint workgroup_count[3];
static GLint workgroup_size[3];
static GLint workgroup_invocations = 0;

static void get_compute_capabilites() {
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, &workgroup_count[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, &workgroup_count[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, &workgroup_count[2]);

    std::cout << "Max workgroup count: "
              << workgroup_count[0] << "x"
              << workgroup_count[1] << "x"
              << workgroup_count[2] << std::endl;

    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &workgroup_size[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &workgroup_size[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &workgroup_size[2]);

    std::cout << "Max workgroup size: "
              << workgroup_size[0] << "x"
              << workgroup_size[1] << "x"
              << workgroup_size[2] << std::endl;

    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &workgroup_invocations);
    
    std::cout << "Max workgroup invocations: " << workgroup_invocations << std::endl;
}

static bool displayed_capabilities = false;

ComputeShader::ComputeShader(const std::string path)
: Program({Shader::comp(path)}) {
    if(!displayed_capabilities) {
        get_compute_capabilites();
        displayed_capabilities = true;
    }
}

void ComputeShader::dispatch(int workgroupX, int workgroupY, int workgroupZ) const {
    glUseProgram(id());
    glDispatchCompute(workgroupX, workgroupY, workgroupZ);
    glUseProgram(0);
}