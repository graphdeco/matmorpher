#pragma once

#include "View.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/Program.hpp"
#include "Morphing/Morpher.hpp"
#include "Utils/Pencil.hpp"
#include "Rendering/FBO.hpp"

class EditorView : public View {
public:
    EditorView(Window* window, float x, float y, float w, float h, Morpher& morpher);

    void set_texture_shown(int what);
    void show_pencil_radius(bool show);
    Pencil& pencil() { return pencil_; }
    void reload_shaders();
    
    void draw() override;

protected:
    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;
    void on_parent_window_resize() override;

private:
    friend class MainWindow;

    Program editor_;
    PatchedPlane patched_plane_;

    Pencil pencil_;
    float mouse_relX_, mouse_relY_;
    bool mouse_pressed_;
    int current_shown_;

    Morpher& morpher_;
    FBO material_render_;
};