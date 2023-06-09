#include "ComputeShader.h"
#include "MathUtils.h"
#include <iostream>
#include <set>

#define DEBUG

static GLint workgroupCount[3];
static GLint workgroupSize[3];
static GLint workgroupInvocations = 0;

static void getComputeCapabilites(GLint* workgroupCount, GLint* workgroupSize, GLint* workgroupInvocations) {
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, &workgroupCount[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, &workgroupCount[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, &workgroupCount[2]);

    std::cout << "Max workgroup count: "
              << workgroupCount[0] << "x"
              << workgroupCount[1] << "x"
              << workgroupCount[2] << std::endl;

    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &workgroupSize[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &workgroupSize[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &workgroupSize[2]);

    std::cout << "Max workgroup size: "
              << workgroupSize[0] << "x"
              << workgroupSize[1] << "x"
              << workgroupSize[2] << std::endl;

    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, workgroupInvocations);
    
    std::cout << "Max workgroup invocations: " << *workgroupInvocations << std::endl;
}

ComputeShader::ComputeShader(const std::string path)
: Program(), configured_(false) {
    addShader(path, GL_COMPUTE_SHADER);
    link();

    if(workgroupInvocations == 0) {
        getComputeCapabilites(workgroupCount, workgroupSize, &workgroupInvocations);
    }
}


static void getDivisors(int n, std::set<int>& divs){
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
    getDivisors(sizeX, localsX);
    getDivisors(sizeY, localsY);
    getDivisors(sizeZ, localsZ);

    const auto& isValidLocalSize = [&](int x, int y, int z){
        int invocs = x * y * z;
        bool valid = invocs <= workgroupInvocations;
        valid = valid && sizeX/x < workgroupCount[0];
        valid = valid && sizeY/y < workgroupCount[1];
        valid = valid && sizeZ/z < workgroupCount[2];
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
                if(isValidLocalSize(x, y, z)) {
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
        std::cerr << "Failed to compute local compute group sizes" << std::endl;
        throw std::runtime_error("Failed to compute local compute group sizes");
    }

    workgroupsX_ = sizeX/localX_;
    workgroupsY_ = sizeY/localY_;
    workgroupsZ_ = sizeZ/localZ_;

    #ifdef DEBUG
    std::cout << "Configured compute shader for program " << id() << std::endl
              << "| Workgroups: "
              << workgroupsX_ << "x" << workgroupsY_ << "x" << workgroupsZ_
              << " = " << workgroupsX_*workgroupsY_*workgroupsZ_ << std::endl
              << "| Local size: "
              << localX_ << "x" << localY_ << "x" << localZ_
              << " = " << localX_*localY_*localZ_ << std::endl;
    #endif

    configured_ = true;
}

void ComputeShader::dispatch() const {
    if(!configured_) {
        std::cerr << "Compute shader not configured for automatic dispatch" << std::endl;
        return;
    }
    use();
    glDispatchComputeGroupSizeARB(workgroupsX_, workgroupsY_, workgroupsZ_, localX_, localY_, localZ_);
}

void ComputeShader::dispatch(int workgroupX, int workgroupY, int workgroupZ) const {
    use();
    glDispatchCompute(workgroupX, workgroupY, workgroupZ);
}