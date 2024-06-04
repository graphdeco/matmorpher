#pragma once

#include "View.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/Program.hpp"
#include "Utils/Camera.hpp"
#include "Morphing/Morpher.hpp"
#include "Utils/Pencil.hpp"
#include "Rendering/SSAO.hpp"

#include <map>

class RenderView : public View {
public:
    enum Meshes { plane, sphere };
    enum Background { sky, transparent };

    RenderView(
        Window* window,
        float x,
        float y,
        float w,
        float h,
        Morpher& morpher,
        Pencil& pencil
    );

    void show_wireframe(bool show);
    void select_mesh(Meshes mesh);
    void set_background(Background bg);
    void show_ssao(bool show);
    Camera& camera() { return camera_; }
    Program& renderer() { return renderer_; }
    SSAO& ssao() { return ssao_; }
    void reload_shaders();
    
    void draw() override;

private:
    friend class MainWindow;
    
    Morpher& morpher_;
    Program renderer_;
    SSAO ssao_;

    bool mouse_pressed_;
    int mouse_button_;
    Camera camera_;

    std::map<Meshes, SPtr<PatchedMesh>> meshes_;
    Meshes current_mesh_;

    bool show_wireframe_;
    Pencil& pencil_;

    glm::vec4 bg_color_;

    bool show_ssao_;

    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;
    void on_parent_window_resize() override;
};