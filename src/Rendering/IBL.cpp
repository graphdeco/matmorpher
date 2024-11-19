#include "IBL.hpp"
#include "Skybox.hpp"
#include "Utils/Common.hpp"
#include "Program.hpp"

#include <memory>
#include <iostream>


IBL::IBL(const Skybox& skybox) {
    static Program irradiance_precompute({
        Shader::vert("../src/Shaders/cubemap.vert"),
        Shader::frag("../src/Shaders/irradiance.frag")
    });

    std::cout << "Precomputing IBL irradiance" << std::endl;

    irradiance_ = std::make_shared<Cubemap>(32, GL_RGB16);
    irradiance_->initialize_faces();
    glBindTextureUnit(0, skybox.cubemap().id());
    irradiance_->update_faces(irradiance_precompute);
    irradiance_->finalize_faces();

    std::cout << "Done precomputing IBL irradiance." << std::endl;
}