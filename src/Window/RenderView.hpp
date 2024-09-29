#pragma once

#include "View.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/Program.hpp"
#include "Utils/Camera.hpp"
#include "Morphing/Morpher.hpp"
#include "Utils/Pencil.hpp"
#include "Rendering/SSAO.hpp"
#include "Rendering/Skybox.hpp"
#include "Rendering/IBL.hpp"

#include <map>

class RenderView : public View {
public:
    /// The current mesh being displayed
    enum class Meshes {
        kPlane, kSphere
    } current_mesh;
    
    /// The current background rendered
    enum class Background {
        kSky, kTransparent
    } bg_selection;

    // Whether or not to show the mesh in wireframe
    bool show_wireframe;
    // Whether or not to show the SSAO texture on the mesh
    bool show_ssao;
    // Height displacement scale
    float hf_scale;
    // id to the texture being shown in the editor
    int texture_shown;
    // Whether or not to use SSAO during rendering
    bool ssao_enabled;

    // PBR renderer
    Program renderer;
    // SSAO renderer
    SSAO ssao;
    // Camera for view
    Camera camera;

    RenderView(
        Window* window,
        float x,
        float y,
        float w,
        float h,
        SPtr<Morpher> morpher,
        SPtr<Pencil> pencil,
        const fs::path& skyHDRMap
    );

    void draw() override;

private:
    friend class MainWindow;

    bool mouse_pressed_;
    int mouse_button_;

    std::map<Meshes, SPtr<PatchedMesh>> meshes_;

    SPtr<Morpher> morpher_;
    SPtr<Pencil> pencil_;

    Skybox skybox_;
    UPtr<IBL> ibl_;

    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;
    void on_parent_window_resize() override;
};