#pragma once

#include "Window/Window.hpp"
#include "Morphing/Morpher.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"
#include "Utils/Common.hpp"

#include <vector>
#include <memory>


class MainWindow : public Window {
public:
    bool use_linear;
    int tess_level;
    bool gui_on;
    bool show_texture_on_render;

    enum class ScreenshotMode { 
        kFull, kRender, kTexture
    } screenshot_mode;

    std::vector<float> interps;
    
    MainWindow(GLFWwindow* handle, SPtr<Morpher> morpher);

    void update() override;
    void on_key(unsigned int codepoint) override;
    void on_mouse_button(int button, int action, int mods);
    void on_mouse_position(double xpos, double ypos);
    void on_scroll(double xoffset, double yoffset);
    void on_window_resize(int width, int height);

private:
    SPtr<Morpher> morpher_;
    SPtr<RenderView> render_view_;
    SPtr<EditorView> editor_view_;

    void gui();
};