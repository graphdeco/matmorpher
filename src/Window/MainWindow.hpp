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
    bool use_linear;
    int pencil_mat;
    float pencil_incr;
    bool wrap_pencil;
    int tess_level;
    bool gui_on;

    enum Screenshot { 
        full, render, texture
    } screenshot_mode;

    std::vector<float> interps;
    
    MainWindow(
        GLFWwindow* handle,
        GLsizei m_width,
        GLsizei m_height,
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

    SPtr<RenderView> render_view_;
    SPtr<EditorView> editor_view_;
};