#include "RenderView.hpp"
#include "MainWindow.hpp"
#include <iostream>

RenderView::RenderView(
    Window* window,
    float x,
    float y,
    float w,
    float h,
    SPtr<Morpher> morpher,
    SPtr<Pencil> pencil,
    const fs::path& skyHDRMap
) : View(window, x, y, w, h),
    morpher_(morpher),
    pencil_(pencil),
    renderer({
        Shader::vert("../src/Shaders/simple.vert"),
        Shader::frag("../src/Shaders/lighting.frag")
    }),
    ssao(width(), height()),
    camera(5.f, 0.01f, 0.005f, 0.25f),
    mouse_pressed_(false),
    mouse_button_(-1),
    meshes_({
        {Meshes::kPlane, std::make_shared<PatchedPlane>(32)},
        {Meshes::kSphere, std::make_shared<PatchedSphere>(64, 64, 1.f)}
    }),
    current_mesh(Meshes::kPlane),
    bg_selection(Background::kSky),
    show_wireframe(false),
    show_ssao(false),
    hf_scale(1.f),
    texture_shown(-1),
    ssao_enabled(true),
    skybox_(skyHDRMap)
{
    ibl_ = std::make_unique<IBL>(skybox_);
}

void RenderView::on_mouse_button(int button, int action, int mods) {
    switch(action) {
    case GLFW_PRESS:
        mouse_pressed_ = true;
        camera.new_drag();
        break;
    case GLFW_RELEASE:
        mouse_pressed_ = false;
        break;
    }
    mouse_button_ = button;
}

void RenderView::on_mouse_position(double xpos, double ypos) {
    if(!mouse_pressed_) return;

    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    switch(mouse_button_){
    case GLFW_MOUSE_BUTTON_LEFT:
        camera.update(x, y, Camera::Mode::kRotateAround);
        break;
    case GLFW_MOUSE_BUTTON_MIDDLE:
        camera.update(x, y, Camera::Mode::kDragCenter);
        break;
    }
}

void RenderView::on_parent_window_resize() {
    morpher_->resize(width(), height());
    ssao.resize(width(), height());
}

void RenderView::on_scroll(double xoffset, double yoffset) {
    camera.zoom(static_cast<float>(yoffset));
}

void RenderView::draw() {
    glViewport(x(), y(), width(), height());
    
    Morpher& morpher = *morpher_;
    glm::mat4 projection = glm::perspective(glm::pi<float>() * 0.25f, aspect(), 0.1f, 100.f);
    glm::mat4 view = camera.view_matrix();
    morpher["projection"] = projection;
    morpher["view"] = view;
    morpher["showTexture"] = texture_shown;
    morpher["heightFactorScale"] = hf_scale;
    morpher["wireframe"] = show_wireframe;

    if(show_wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    morpher.draw(*meshes_.at(current_mesh), pencil_->texture());
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    const FBO& gbuf = morpher.gbuffer();
    if(ssao_enabled || show_ssao) {
        ssao.update(gbuf.color(6), gbuf.color(7), projection);
    }

    renderer["camPos"] = camera.position();
    if(show_wireframe || show_ssao || texture_shown != -1) {
        renderer["colorOnly"] = true;
    } else {
        renderer["colorOnly"] = false;
    }
    if(bg_selection == Background::kSky) {
        skybox_.draw(projection, view);
        // static Cube cube;
        // glDepthMask(GL_FALSE);
        // skybox_.renderer().use();
        // skybox_.renderer()["projection"] = projection;
        // skybox_.renderer()["view"] = view;
        // glBindTextureUnit(0, ibl_->irradiance()->id() /*skybox_.cubemap().id()*/);
        // cube.draw();
        // glDepthMask(GL_TRUE);
    }
    renderer["ssaoEnabled"] = ssao_enabled;

    if(show_ssao) {
        renderer["colorIsGrayscale"] = true;
    } else {
        renderer["colorIsGrayscale"] = false;
    }

    glBindTextureUnit(0, gbuf.depth().id());
    glBindTextureUnit(1, gbuf.color(0).id());
    glBindTextureUnit(2, gbuf.color(1).id());
    if(show_ssao) {
        glBindTextureUnit(3, ssao.texture().id());
    } else {
        glBindTextureUnit(3, gbuf.color(2).id());
    }
    glBindTextureUnit(4, gbuf.color(3).id());
    glBindTextureUnit(5, gbuf.color(4).id());
    glBindTextureUnit(6, gbuf.color(5).id());
    glBindTextureUnit(7, ssao.texture().id());
    glBindTextureUnit(8, ibl_->irradiance()->id());
    
    renderer.use();
    Plane::quad().draw();
}
