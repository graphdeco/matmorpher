#include <iostream>
#include <set>
#include <glad/glad.h>

#include "ComputeShader.hpp"
#include "MathUtils.hpp"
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
: Program({Shader::comp(path)}), configured_(false) {
    if(!displayed_capabilities) {
        get_compute_capabilites();
        displayed_capabilities = true;
    }
}


static void get_divisors(int n, std::set<int>& divs){
    int r = floorSqrt(n) + 1;
    for(int i = 1; i < r; i++){
        if(n % i == 0) {
            divs.insert(i);
            divs.insert(n/i);
        }
    }
}

void ComputeShader::configure(int sizeX, int sizeY, int sizeZ){
    // Compute optimal size of workgroups

    std::set<int> localsX, localsY, localsZ;
    get_divisors(sizeX, localsX);
    get_divisors(sizeY, localsY);
    get_divisors(sizeZ, localsZ);

    const auto& is_valid_local_size = [&](int x, int y, int z){
        int invocs = x * y * z;
        bool valid = invocs <= workgroup_invocations;
        valid = valid && sizeX/x < workgroup_count[0];
        valid = valid && sizeY/y < workgroup_count[1];
        valid = valid && sizeZ/z < workgroup_count[2];
        return valid;
    };

    const auto& sparsity = [](int x, int y, int z) {
        return std::abs(x-y) + std::abs(x-z) + std::abs(y-z);
    };

    localX_ = 0;
    localY_ = 0;
    localZ_ = 0;
    for(int x : localsX) {
        for(int y : localsY) {
            for(int z : localsZ) {
                if(is_valid_local_size(x, y, z)) {
                    int invocs = x*y*z;
                    int curInvocs =  localX_*localY_*localZ_;
                    int sparse = sparsity(x, y, z);
                    int curSparse = sparsity(localX_, localY_, localZ_);
                    if(invocs > curInvocs || (invocs == curInvocs && sparse < curSparse)) {
                        localX_ = x;
                        localY_ = y;
                        localZ_ = z;
                    }
                }
            }
        }
    }

    if(localX_ == 0 || localY_ == 0 || localZ_ == 0) {
        ERROR("Failed to compute local compute group sizes");
    }

    workgroupsX_ = sizeX/localX_;
    workgroupsY_ = sizeY/localY_;
    workgroupsZ_ = sizeZ/localZ_;

    std::cout << "Configured compute shader for program " << id() << std::endl
              << "| Workgroups: "
              << workgroupsX_ << "x" << workgroupsY_ << "x" << workgroupsZ_
              << " = " << workgroupsX_*workgroupsY_*workgroupsZ_ << std::endl
              << "| Local size: "
              << localX_ << "x" << localY_ << "x" << localZ_
              << " = " << localX_*localY_*localZ_ << std::endl;

    configured_ = true;
}

void ComputeShader::dispatch() const {
    if(!configured_) {
        std::cerr << "Compute shader not configured for automatic dispatch" << std::endl;
        return;
    }
    glUseProgram(id());
    glDispatchComputeGroupSizeARB(workgroupsX_, workgroupsY_, workgroupsZ_, localX_, localY_, localZ_);
    glUseProgram(0);
}

void ComputeShader::dispatch(int workgroupX, int workgroupY, int workgroupZ) const {
    glUseProgram(id());
    glDispatchCompute(workgroupX, workgroupY, workgroupZ);
    glUseProgram(0);
}