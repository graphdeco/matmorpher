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
    enum Meshes {
        plane, sphere
    } current_mesh;

    enum Background {
        sky, transparent
    } bg_selection;

    bool show_wireframe;
    bool show_ssao;
    float hf_scale;
    int texture_shown;
    bool ssao_enabled;

    Program renderer;
    SSAO ssao;
    Camera camera;

    RenderView(
        Window* window,
        float x,
        float y,
        float w,
        float h,
        SPtr<Morpher> morpher,
        SPtr<Pencil> pencil
    );

    void reload_shaders();
    void draw() override;

private:
    friend class MainWindow;

    bool mouse_pressed_;
    int mouse_button_;

    std::map<Meshes, SPtr<PatchedMesh>> meshes_;

    SPtr<Morpher> morpher_;
    SPtr<Pencil> pencil_;

    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;
    void on_parent_window_resize() override;
};