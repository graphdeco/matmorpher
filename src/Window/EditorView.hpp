#pragma once

#include "View.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/Program.hpp"
#include "Morphing/Morpher.hpp"
#include "Utils/Pencil.hpp"
#include "Rendering/FBO.hpp"
#include "Utils/Common.hpp"

class EditorView : public View {
public:
    // Renderer for the editor/pencil side
    Program editor;
    // Pencil for editing the materials
    SPtr<Pencil> pencil;

    // Current id of the texture being shown on the eitor view
    int current_shown;
    // Whether or not to display the pencil circle
    bool pencil_shown;
    // Current index of the material used to paint
    int pencil_mat;
    // Current pencil strength/increment
    float pencil_incr;
    // Whether or not to wrap (overflow) around the interpolation
    // texture with the pencil.
    bool wrap_pencil;

    EditorView(
        Window* window,
        float x,
        float y,
        float w,
        float h,
        SPtr<Morpher> morpher);

    void draw() override;

protected:
    void on_mouse_button(int button, int action, int mods) override;
    void on_mouse_position(double xpos, double ypos) override;
    void on_scroll(double xoffset, double yoffset) override;

private:
    friend class MainWindow;

    SPtr<Morpher> morpher_;

    float mouse_relX_;
    float mouse_relY_;
    bool mouse_pressed_;
};