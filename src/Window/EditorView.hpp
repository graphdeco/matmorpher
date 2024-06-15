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
    Program editor;
    SPtr<Pencil> pencil;

    int current_shown;
    bool pencil_shown;
    int pencil_mat;
    float pencil_incr;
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