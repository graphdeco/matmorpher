#pragma once

#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Utils/Morpher.h"
#include "Utils/Pencil.h"
#include "Rendering/FBO.h"

class EditorView : public View {
public:
    EditorView(Window* window, float x, float y, float w, float h, Morpher& morpher);

    void set_texture_shown(int what);
    void show_pencil_radius(bool show);
    Pencil& pencil() { return pencil_; }

    void reload_shaders();

protected:
    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;
    
    void draw_view() override;

private:
    Program editor_;
    Plane plane_;
    PatchedPlane patched_plane_;

    Pencil pencil_;
    float mouse_relX_, mouse_relY_;
    bool mouse_pressed_;
    int current_shown_;

    Morpher& morpher_;
    FBO material_render_;
};