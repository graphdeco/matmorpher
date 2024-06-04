#pragma once

#include "Window/Window.hpp"
#include "Morphing/Morpher.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"

#include <map>
#include <optional>
#include <vector>


class MainWindow : public Window {
public:
    MainWindow(
        GLFWwindow* handle,
        GLsizei morpher_width,
        GLsizei morpher_height,
        const std::vector<std::string>& materials
    );

    void update() override;
    void on_key(unsigned int codepoint) override;
    void on_mouse_button(int button, int action, int mods);
    void on_mouse_position(double xpos, double ypos);
    void on_scroll(double xoffset, double yoffset);
    void on_window_resize(int width, int height);

protected:
    void gui();
private:
    Morpher morpher_;

    std::vector<float> interp_values_;

    enum Screenshot { 
        full, render, texture
    } screenshot_mode_;

    bool use_linear_;
    int pencil_mat_;
    float pencil_incr_;
    bool wrap_pencil_;
    int rendered_mesh_;
    int tess_level_;
    float hf_scale_;
    int background_;
    int texture_shown_;
    bool gui_on_;
    bool show_circle_;
    bool wireframe_;
    bool show_ssao_;

    SPtr<RenderView> render_view_;
    SPtr<EditorView> editor_view_;

    void init_shaders();
};